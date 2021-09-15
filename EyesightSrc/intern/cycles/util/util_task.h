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

#ifndef __UTIL_TASK_H__
#define __UTIL_TASK_H__

#include <atomic>
#include <memory>

#include "util/util_list.h"
#include "util/util_string.h"
#include "util/util_thread.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class Task;
class TaskPool;
class TaskScheduler;

/* Notes on Thread ID
 *
 * Thread ID argument reports the 0-based ID of a working thread from which
 * the run() callback is being invoked. Thread ID of 0 denotes the thread from
 * which wait_work() was called.
 *
 * DO NOT use this ID to control execution flaw, use it only for things like
 * emulating TLS which does not affect on scheduling. Don't use this ID to make
 * any decisions.
 *
 * It is to be noted here that dedicated task pool will always report thread ID
 * of 0.
 */

typedef function<void(int thread_id)> TaskRunFunction;

/* Task
 *
 * Base class for tasks to be executed in threads. */

class Task
{
public:
	Task() {};
	explicit Task(const TaskRunFunction& run_) : run(run_) {}

	virtual ~Task() {}

	TaskRunFunction run;
};

/* Task Pool
 *
 * Pool of tasks that will be executed by the central TaskScheduler.For each
 * pool, we can wait for all tasks to be done, or cancel them before they are
 * done.
 *
 * The run callback that actually executes the task may be created like this:
 * function_bind(&MyClass::task_execute, this, _1, _2) */

class TaskPool
{
public:
	struct Summary {
		/* Time spent to handle all tasks. */
		double time_total;

		/* Number of all tasks handled by this pool. */
		int num_tasks_handled;

		/* A full multiline description of the state of the pool after
		 * all work is done.
		 */
		string full_report() const;
	};

	TaskPool();
	~TaskPool();

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//void push(Task *task, bool front = false);
	void push(std::shared_ptr<Task> spTask, bool front = false);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	void push(const TaskRunFunction& run, bool front = false);

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//void wait_work(Summary *stats = NULL);	/* work and wait until all tasks are done */
    bool wait(bool bAsync, bool bDoJob = false, Summary *stats = NULL);
	int  get_num_tasks();
	//void cancel();		/* cancel all tasks, keep worker threads running */
    bool cancel(bool bAsync);		/* cancel all tasks, keep worker threads running */
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	void stop();		/* stop all worker threads */

	bool canceled();	/* for worker threads, test if canceled */

protected:
	friend class TaskScheduler;

	int num_decrease(int done);
	int num_increase();

	thread_mutex		m_mutexNum__mutex;
	thread_condition_variable 
						m_condNum;
	int					m_iNum__mutex;
	std::atomic<bool>	m_bDoCancel__atomic;
	
	/* Time time stamp of first task pushed. */
	double 				m_start_time__mutex;

	/* Number of all tasks handled by this pool. */
	int 				m_num_tasks_handled__mutex;
};

/* Task Scheduler
 * 
 * Central scheduler that holds running threads ready to execute tasks. A singe
 * queue holds the task from all pools. */

class TaskScheduler
{
public:
	static void init(int num_threads = 0);
	static void exit();
	static void free_memory();

	/* number of threads that can work on task */
	static int num_threads() { return threads.size(); }

	/* test if any session is using the scheduler */
	static bool active() { return users != 0; }

    static int num_queue_size();

protected:
	friend class TaskPool;

	struct Entry
	{
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
		//Task *task;
		std::shared_ptr<Task>  spTask;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
		TaskPool *pool;

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER

		Entry()
			: spTask()
			, pool(nullptr) 
		{}

        Entry(const Entry& rhs_)
            : spTask(rhs_.spTask)
            , pool(rhs_.pool)
        {
        }

		Entry(Entry&&rhs_)
			: pool(rhs_.pool)
		{
			spTask.swap(rhs_.spTask);
			rhs_.pool = nullptr;
		}

        Entry& operator = (const Entry& rhs_)
        {
            if (this != &rhs_)
            {
                spTask = rhs_.spTask;
                pool = rhs_.pool;
            }
            return *this;
        }

		Entry& operator = (Entry&& rhs_)
		{
			if (this != &rhs_)
			{
				spTask.swap(rhs_.spTask); rhs_.spTask.reset();
				pool = rhs_.pool; rhs_.pool = nullptr;
			}
			return *this;
		}
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	};

	static thread_mutex mutex;
	static int users;
	static vector<thread*> threads;
	static std::atomic<bool>   ms_bDoExit__atomic;

	static list<Entry> queue;
	static thread_mutex queue_mutex;
	static thread_condition_variable queue_cond;

	static void thread_run(int thread_id);
	static bool thread_wait_pop(Entry& entry);

	static void push(Entry& entry, bool front);
	static void clear(TaskPool *pool);
};

/* Dedicated Task Pool
 *
 * Like a TaskPool, but will launch one dedicated thread to execute all tasks.
 *
 * The run callback that actually executes the task may be created like this:
 * function_bind(&MyClass::task_execute, this, _1, _2) */

class DedicatedTaskPool
{
public:
	DedicatedTaskPool();
	~DedicatedTaskPool();

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//void push(Task *task, bool front = false);
	void push(std::shared_ptr<Task> spTask, bool front = false);
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	void push(const TaskRunFunction& run, bool front = false);

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//void wait();        /* wait until all tasks are done */
	//void cancel();		/* cancel all tasks, keep worker thread running */
    bool wait(bool bAsync);        /* wait until all tasks are done */
    bool cancel(bool bAsync);		/* cancel all tasks, keep worker thread running */
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	void stop();		/* stop worker thread */

	bool canceled();	/* for worker thread, test if canceled */

	int  get_num_tasks();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

protected:
	void num_decrease(int done);
	void num_increase();

	void thread_run__thread();
//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//bool thread_wait_pop(Task*& entry);
	std::shared_ptr<Task> thread_wait_pop__thread();
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER

	void clear();

	thread_mutex m_mutexNum__mutex;
	thread_condition_variable m_condNum;
	int m_iNum__mutex;

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
	//list<Task*> queue;
	list<std::shared_ptr<Task> > m_queue__mutex;
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER
	thread_mutex			m_mutexQueue__mutex;
	thread_condition_variable 
							m_condQueue;

	std::atomic<bool>		m_bDoCancel__atomic;
	std::atomic<bool>		m_bDoExit__atomic;

	std::unique_ptr<thread> m_spWorkerThread;
};

CCL_NAMESPACE_END

#endif

