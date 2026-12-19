//
//  Created by Matt Hartley on 15/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include <core/core.h>
#include <core/sys.h>
#include <pthread.h>
#include "sys_pc.h"


// pthread_mutex_t startSignalMutex = PTHREAD_MUTEX_INITIALIZER;
// pthread_cond_t startSignal = PTHREAD_COND_INITIALIZER;
// sys_sem_t startSignal;

void AddThreadJob(thread_job_t job)
{
	state_t* state = GetState();

	assert(state->numThreadJobs < array_size(state->threadJobs));

	state->threadJobs[state->numThreadJobs++] = job;
}

void ResetThreadJobs()
{
	state_t* state = GetState();

	state->numThreadJobs = 0;
	state->threadJobIndex = 0;
	state->numThreadJobsDone = 0;
}

bool_t DoNextJobIfAny()
{
	state_t* state = GetState();

	// TODO: I think its possible for WaitForWorkerThreads to finish early
	// 		cause jobIndex get incremented but the job is still being done.
	// 		needs testing
	// for (;;) {
		int jobIndex = sys_atomic_add32(&state->threadJobIndex, 1);
		if (jobIndex < state->numThreadJobs) {
			thread_job_t job = state->threadJobs[jobIndex];
			job.routine(job.userData);

			int jobsDone = sys_atomic_add32(&state->numThreadJobsDone, 1);
		// } else {
			// break;
		// }
	// }
			sys_post_sem(&state->workerThreadDoneSignal);

			// int semValue;
			// sem_getvalue(&state->workerThreadSignal.handle, &semValue);
			// // print("sem %i \n", semValue);
			// int doneSemValue;
			// sem_getvalue(&state->workerThreadDoneSignal.handle, &doneSemValue);
			// print("did job, signal=%i, done signal=%i, done counter=%i \n", semValue, doneSemValue, jobsDone+1);

			return TRUE;
		}

	return FALSE;
}

void* WorkerThreadRoutine(void* data)
{
	state_t* state = GetState();

	pthread_t threadid = pthread_self();

	pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
	pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);

	for (;;) {

		// pthread_mutex_lock(&startSignalMutex);
		// pthread_cond_wait(&startSignal, &startSignalMutex);
		// pthread_mutex_unlock(&startSignalMutex);

		if (!DoNextJobIfAny()) {
			sys_wait_for_sem(&state->workerThreadSignal);
		}
	}
}

void* WorkerThreadExit(void* data)
{
	pthread_exit(NULL);
}

void StartWorkerThreads()
{
	state_t* state = GetState();

	// print("signal threads \n");
	// pthread_mutex_lock(&startSignalMutex);
	// pthread_cond_broadcast(&startSignal);
	// pthread_mutex_unlock(&startSignalMutex);

	// sys_post_sem(&state->workerThreadSignal);
	// sys_post_sem(&state->workerThreadSignal);
	// sys_post_sem(&state->workerThreadSignal);
	// sys_post_sem(&state->workerThreadSignal);

	for (int i=0; i<state->numThreadJobs; ++i) {
		sys_post_sem(&state->workerThreadSignal);
	}
}

void WaitForWorkerThreads()
{
	state_t* state = GetState();

#if 0
	for (;;) {
		sys_wait_for_sem(&state->workerThreadDoneSignal);

		int jobsDone = sys_atomic_read32(&state->numThreadJobsDone);
		if (jobsDone >= state->numThreadJobs) {
			break;
		}
	}
#endif

	// while (DoNextJobIfAny());
	for (;;) {
		int jobsDone = sys_atomic_read32(&state->numThreadJobsDone);
		if (jobsDone < state->numThreadJobs) {
			DoNextJobIfAny();
		} else {
			break;
		}
	}

	// print("jobs %i, %i \n", sys_atomic_read32(&state->numThreadJobsDone), state->numThreadJobs);
}

void RunWorkerThreads()
{
	state_t* state = GetState();

	state->threadJobIndex = 0;

	// state->threadJobIndex = 0;
	// state->numThreadJobs = 4;
	StartWorkerThreads();
	WaitForWorkerThreads();

	ResetThreadJobs();
}

sys_thread_t threads[64];
int threadsToCreate = 0;
void CreateWorkerThreads()
{
	// pthread_mutex_init(&startSignalMutex, NULL);
	// pthread_cond_init(&startSignal, NULL);
	state_t* state = GetState();

	sys_init_sem(&state->workerThreadSignal, 0);
	sys_init_sem(&state->workerThreadDoneSignal, 0);

	int processors = sys_num_logical_procesors();
	if (processors > 2) {
		threadsToCreate = processors - 2;
	}

	threadsToCreate = 4;

	// pthread_t mainThread = pthread_self();
	sys_thread_affinity(sys_get_thread(), 0);

	// static int numbers[] = { 1, 2, 3, 4 };
	threadsToCreate = smin(threadsToCreate, array_size(threads));
	for (int i=0; i<threadsToCreate; ++i) {
		sys_thread_t thread = sys_create_thread(WorkerThreadRoutine, (void*)((uint64_t)i));
		sys_thread_affinity(thread, 1 + i);
		
		threads[i] = thread;
	}

	// int cpu = sched_getcpu();
	// print("cpu %i \n", cpu);

	print("processors %i, creating %i threads... \n", processors, threadsToCreate);
}

void ExitWorkerThreads()
{
	state_t* state = GetState();

	for (int i=0; i<threadsToCreate; ++i) {
		// pthread_exit(threads[i]);
		// pthread_cancel(threads[i]);

		AddThreadJob((thread_job_t){
			.routine = WorkerThreadExit,
			.userData = NULL,
		});
		sys_post_sem(&state->workerThreadSignal);
	}

	for (int i=0; i<threadsToCreate; ++i) {
		pthread_join(threads[i], NULL);
		print("thread %i exited \n", i);
	}
}
