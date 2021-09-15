/*
 * Copyright 2011-2013 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "util/util_foreach.h"
#include "util/util_logging.h"
#include "util/util_system.h"
#include "util/util_task.h"
#include "util/util_time.h"

//#define THREADING_DEBUG_ENABLED

#ifdef THREADING_DEBUG_ENABLED
#include <stdio.h>
#define THREADING_DEBUG(...) do { printf(__VA_ARGS__); fflush(stdout); } while(0)
#else
#define THREADING_DEBUG(...)
#endif

CCL_NAMESPACE_BEGIN

/* Task Scheduler */

thread_mutex TaskScheduler::mutex;
int TaskScheduler::users = 0;
vector<thread*> TaskScheduler::threads;
std::atomic<bool> TaskScheduler::ms_bDoExit__atomic(false);

list<TaskScheduler::Entry> TaskScheduler::queue;
thread_mutex TaskScheduler::queue_mutex;
thread_condition_variable TaskScheduler::queue_cond;


/* Task Pool */

TaskPool::TaskPool()
: m_bDoCancel__atomic(false)
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	m_iNum__mutex = 0;
}

TaskPool::~TaskPool()
{
	stop();
}

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
//void TaskPool::push(Task *task, bool front)
void TaskPool::push(std::shared_ptr<Task> spTask, bool front)
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
{
	TaskScheduler::Entry entry;

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//entry.task = task;
	entry.spTask.swap(spTask);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	entry.pool = this;

	TaskScheduler::push(entry, front);
}

void TaskPool::push(const TaskRunFunction& run, bool front)
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER

	//push(new Task(run), front);
	push(std::make_shared<Task>(run), front);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}


int  TaskPool::get_num_tasks()
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	return m_iNum__mutex;
}


//{{ robobeg : 2017-10-24
//void TaskPool::wait_work(Summary *stats)
bool TaskPool::wait(bool bAsync, bool bDoJob, Summary *stats)
//}} robobeg : 2017-10-24
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);

	while(m_iNum__mutex != 0) 
	{
//{{ robobeg : 2017-10-24
        if ( bDoJob == true )
        {
		    num_lock.unlock();

            TaskScheduler::Entry work_entry;
            bool found_entry = false;
            {
		        thread_scoped_lock queue_lock(TaskScheduler::queue_mutex);

		        /* find task from this pool. if we get a task from another pool,
		         * we can get into deadlock */


		        list<TaskScheduler::Entry>::iterator it;

		        for(it = TaskScheduler::queue.begin(); it != TaskScheduler::queue.end(); it++)
                {
			        TaskScheduler::Entry& entry = *it;

			        if(entry.pool == this) 
                    {
        //{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
				        //work_entry = entry;
				        work_entry = std::move(entry);
        //}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
				        found_entry = true;
				        TaskScheduler::queue.erase(it);
				        break;
			        }
		        }
            }

		    /* if found task, do it, otherwise wait until other tasks are done */
		    if(found_entry == true)
            {
			    /* run task */
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
			    //work_entry.task->run();
			    /* delete task */
			    //delete work_entry.task;
			    work_entry.spTask->run(0);
			    work_entry.spTask.reset();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

			    /* notify pool task was done */
                num_decrease(1);
		    }

		    num_lock.lock();
		    if(m_iNum__mutex == 0)
			    break;

            if (found_entry == true)
                continue;
        }

        if (bAsync == true)
            return true;

		//if(!found_entry) 
//}} robobeg : 2017-10-24
        {
			THREADING_DEBUG("m_iNum__mutex==%d, Waiting for condition in TaskPool::wait_work !found_entry\n", m_iNum__mutex);
			m_condNum.wait(num_lock);
			THREADING_DEBUG("m_iNum__mutex==%d, condition wait done in TaskPool::wait_work !found_entry\n", m_iNum__mutex);
		}
	}

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	m_bDoCancel__atomic.store(false);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	if(stats != NULL) 
	{
		stats->time_total = time_dt() - m_start_time__mutex;
		stats->num_tasks_handled = m_num_tasks_handled__mutex;
	}

    return false;
}

//{{ robobeg : 2017-10-24
//void TaskPool::cancel(bool bAsync)
bool TaskPool::cancel(bool bAsync)
//}} robobeg : 2017-10-24
{
	m_bDoCancel__atomic.store(true);

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	TaskScheduler::clear(this);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	
	{
		thread_scoped_lock num_lock(m_mutexNum__mutex);

		while(m_iNum__mutex != 0) 
        {
//{{ robobeg : 2017-10-24
            if (bAsync == true)
                return false;
//}} robobeg : 2017-10-24
			THREADING_DEBUG("m_iNum__mutex==%d, Waiting for condition in TaskPool::cancel\n", m_iNum__mutex);
			m_condNum.wait(num_lock);
			THREADING_DEBUG("m_iNum__mutex==%d condition wait done in TaskPool::cancel\n", m_iNum__mutex);
		}
	}

	m_bDoCancel__atomic.store(false);
//{{ robobeg : 2017-10-24
    return true;
//}} robobeg : 2017-10-24
}

void TaskPool::stop()
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	m_bDoCancel__atomic.store( true );
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	TaskScheduler::clear(this);

	assert(m_iNum__mutex == 0);
}

bool TaskPool::canceled()
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//return m_bDoCancel__atomic;
	return m_bDoCancel__atomic.load() || TaskScheduler::ms_bDoExit__atomic.load();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

int TaskPool::num_decrease(int done)
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	m_iNum__mutex -= done;

	assert(m_iNum__mutex >= 0);
//{{ robobeg : 2017-12-15
    if (m_iNum__mutex == 0)
    {
        THREADING_DEBUG("m_iNum__mutex==%d, notifying all in TaskPool::num_decrease\n", m_iNum__mutex);
        m_condNum.notify_all();
    }
    return m_iNum__mutex;
//}} robobeg : 2017-12-15
}

int TaskPool::num_increase()
{
    
    thread_scoped_lock num_lock(m_mutexNum__mutex);
	if(m_num_tasks_handled__mutex == 0) 
	{
		m_start_time__mutex = time_dt();
	}
	m_iNum__mutex++;
	m_num_tasks_handled__mutex++;
	THREADING_DEBUG("m_iNum__mutex==%d, notifying all in TaskPool::num_increase\n", m_iNum__mutex);
	m_condNum.notify_all();

    return m_iNum__mutex;
}

/*static*/
int TaskScheduler::num_queue_size()
{
    thread_scoped_lock queue_lock(queue_mutex);
    return queue.size();
}

void TaskScheduler::init(int num_threads)
{
	thread_scoped_lock lock(mutex);

	/* multiple cycles instances can use this task scheduler, sharing the same
	 * threads, so we keep track of the number of users. */
	if(users == 0) {
		ms_bDoExit__atomic = false;

        const bool use_auto_threads = (num_threads == 0);
        if (use_auto_threads) {
            /* automatic number of threads */
            num_threads = system_cpu_thread_count();
        }
		VLOG(1) << "Creating pool of " << num_threads << " threads.";

		/* launch threads that will be waiting for work */
		threads.resize(num_threads);

		const int num_groups = system_cpu_group_count();
		unsigned short num_process_groups = 0;
		vector<unsigned short> process_groups;
		int current_group_threads = 0;
		if(num_groups > 1) {
			process_groups.resize(num_groups);
			num_process_groups = system_cpu_process_groups(num_groups, 
			                                               &process_groups[0]);
			if(num_process_groups == 1) {
				current_group_threads = system_cpu_group_thread_count(process_groups[0]);
			}
		}
		int thread_index = 0;
		for(int group = 0; group < num_groups; ++group) {
			/* NOTE: That's not really efficient from threading point of view,
			 * but it is simple to read and it doesn't make sense to use more
			 * user-specified threads than logical threads anyway.
			 */
			int num_group_threads = (group == num_groups - 1)
			        ? (threads.size() - thread_index)
			        : system_cpu_group_thread_count(group);
			for(int group_thread = 0;
				group_thread < num_group_threads && thread_index < threads.size();
				++group_thread, ++thread_index)
			{
				/* NOTE: Thread group of -1 means we would not force thread affinity. */
				int thread_group;
				if(num_groups == 1) {
					/* Use default affinity if there's only one CPU group in the system. */
					thread_group = -1;
				}
				else if(use_auto_threads &&
				        num_process_groups == 1 &&
						num_threads <= current_group_threads)
				{
					/* If we fit into curent CPU group we also don't force any affinity. */
					thread_group = -1;
				}
				else {
					thread_group = group;
				}
				threads[thread_index] = new thread(function_bind(&TaskScheduler::thread_run,
				                                                 thread_index + 1),
				                                   thread_group);
			}
		}
	}
	
	users++;
}

void TaskScheduler::exit()
{
	thread_scoped_lock lock(mutex);

	users--;

	if(users == 0) {
		/* stop all waiting threads */
		TaskScheduler::queue_mutex.lock();
		ms_bDoExit__atomic = true;
		TaskScheduler::queue_cond.notify_all();
		TaskScheduler::queue_mutex.unlock();

		/* delete threads */
		foreach(thread *t, threads) {
			t->join();
			delete t;
		}

		threads.clear();
	}
}

void TaskScheduler::free_memory()
{
	assert(users == 0);
	threads.free_memory();
}

bool TaskScheduler::thread_wait_pop(Entry& entry)
{
	thread_scoped_lock queue_lock(queue_mutex);

	while(queue.empty() && !ms_bDoExit__atomic)
		queue_cond.wait(queue_lock);

	if(queue.empty()) {
		assert(ms_bDoExit__atomic);
		return false;
	}
	
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//entry = queue.front();
	entry = std::move(queue.front());
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	queue.pop_front();

	return true;
}

void TaskScheduler::thread_run(int thread_id)
{
	Entry entry;

	/* todo: test affinity/denormal mask */

	/* keep popping off tasks */

	while(thread_wait_pop(entry)) 
    {
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
		/* run task */
		//entry.task->run(thread_id);

		///* delete task */
		//delete entry.task;


        entry.spTask->run(thread_id);
		entry.spTask.reset();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

		/* notify pool task was done */
		entry.pool->num_decrease(1);

	}
}

void TaskScheduler::push(Entry& entry, bool front)
{
	entry.pool->num_increase();




	/* add entry to queue */
	thread_scoped_lock queue_lock(TaskScheduler::queue_mutex);
	if(front)
		TaskScheduler::queue.push_front(entry);
	else
		TaskScheduler::queue.push_back(entry);

	TaskScheduler::queue_cond.notify_one();
}

void TaskScheduler::clear(TaskPool *pool)
{
	thread_scoped_lock queue_lock(TaskScheduler::queue_mutex);

	/* erase all tasks from this pool from the queue */
	list<Entry>::iterator it = queue.begin();
	int done = 0;

	while(it != queue.end()) {
		Entry& entry = *it;

		if(entry.pool == pool)
		{
			done++;
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
			//delete entry.task;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

			it = queue.erase(it);
		}
		else
			it++;
	}

	queue_lock.unlock();

	/* notify done */
	pool->num_decrease(done);

}

/* Dedicated Task Pool */

DedicatedTaskPool::DedicatedTaskPool()
: m_iNum__mutex(0)
, m_bDoCancel__atomic(false)
, m_bDoExit__atomic(false)
{
	m_spWorkerThread.reset( new thread(function_bind(&DedicatedTaskPool::thread_run__thread, this)) );
}

DedicatedTaskPool::~DedicatedTaskPool()
{
	stop();
	if (m_spWorkerThread)
	{
		m_spWorkerThread->join();
		m_spWorkerThread.reset();
	}
}

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
//void DedicatedTaskPool::push(Task *task, bool front)
void DedicatedTaskPool::push(std::shared_ptr<Task> spTask, bool front)
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
{
	num_increase();

	/* add task to queue */
	thread_scoped_lock(m_mutexQueue__mutex);
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//if(front)
	//	queue.push_front(task);
	//else
	//	queue.push_back(task);
	if (front)
		m_queue__mutex.push_front(std::move(spTask));
	else
		m_queue__mutex.push_back(std::move(spTask));
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	m_condQueue.notify_one();
}

void DedicatedTaskPool::push(const TaskRunFunction& run, bool front)
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//push(new Task(run), front);
	push(std::make_shared<Task>(), front);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

//{{ robobeg : 2017-10-24
//void DedicatedTaskPool::wait()
bool DedicatedTaskPool::wait(bool bAsync)
//}} robobeg : 2017-10-24
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);

	while(m_iNum__mutex != 0)
    {
//{{ robobeg : 2017-10-24
        if (bAsync == true)
            return true;
//}} robobeg : 2017-10-24
		m_condNum.wait(num_lock);
    }
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	m_bDoCancel__atomic.store(false);
    return false;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

//{{ robobeg : 2017-10-24
//void DedicatedTaskPool::cancel()
bool DedicatedTaskPool::cancel(bool bAsync)
//}} robobeg : 2017-10-24
{
	m_bDoCancel__atomic.store(true);

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
    clear();
    //}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

    {
        thread_scoped_lock num_lock(m_mutexNum__mutex);

        while (m_iNum__mutex != 0)
        {
            //{{ robobeg : 2017-10-24
            if (bAsync == true)
                return false;
            //}} robobeg : 2017-10-24
            m_condNum.wait(num_lock);
        }
    }
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
    m_bDoCancel__atomic.store(false);
    return true;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

void DedicatedTaskPool::stop()
{
	clear();

	m_bDoExit__atomic.store(true);
	m_condQueue.notify_all();

//{{ robobeg : 2017-10-24
	//wait();
    wait(false);
//}} robobeg : 2017-10-24

	assert(m_iNum__mutex == 0);
}

bool DedicatedTaskPool::canceled()
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	return m_bDoCancel__atomic.load() || m_bDoExit__atomic.load();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

void DedicatedTaskPool::num_decrease(int done)
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	m_iNum__mutex -= done;

	assert(m_iNum__mutex >= 0);
	if(m_iNum__mutex == 0)

	{
		m_condNum.notify_all();
	}
}

void DedicatedTaskPool::num_increase()
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	m_iNum__mutex++;
	m_condNum.notify_all();
}

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
//bool DedicatedTaskPool::thread_wait_pop(Task*& task)
std::shared_ptr<Task> DedicatedTaskPool::thread_wait_pop__thread()
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
{
	thread_scoped_lock queue_lock(m_mutexQueue__mutex);

	while(m_queue__mutex.empty() && !m_bDoExit__atomic.load())
		m_condQueue.wait(queue_lock);

	if(m_queue__mutex.empty()) 
	{
		assert(m_bDoExit__atomic.load());
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
		//return false;
		return std::shared_ptr<Task>();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	}

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//task = queue.front();
	//queue.pop_front();

	//return true;
	std::shared_ptr<Task> spTask(std::move(m_queue__mutex.front()));
	m_queue__mutex.pop_front();
	return std::move(spTask);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
}

void DedicatedTaskPool::thread_run__thread()
{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//Task *task;
	std::shared_ptr<Task> spTask;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	/* keep popping off tasks */
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//while(thread_wait_pop(task))
	while (spTask = thread_wait_pop__thread())
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	{
		/* run task */
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
		//task->run(0);

		///* delete task */
		//delete task;
		spTask->run(0);
		spTask.reset();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

		/* notify task was done */
		num_decrease(1);
	}
}

void DedicatedTaskPool::clear()
{
	thread_scoped_lock queue_lock(m_mutexQueue__mutex);

	/* erase all tasks from the queue */
	int done = 0;
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//list<Task*>::iterator it = queue.begin();
	//while(it != queue.end()) {
	//	done++;
	//	delete *it;


	//	it = queue.erase(it);
	//}
	done = m_queue__mutex.size();
	m_queue__mutex.clear();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	queue_lock.unlock();

	/* notify done */
	num_decrease(done);
}



int  DedicatedTaskPool::get_num_tasks()
{
	thread_scoped_lock num_lock(m_mutexNum__mutex);
	return m_iNum__mutex;
}


string TaskPool::Summary::full_report() const
{
	string report = "";
	report += string_printf("Total time:    %f\n", time_total);
	report += string_printf("Tasks handled: %d\n", num_tasks_handled);
	return report;
}

CCL_NAMESPACE_END

