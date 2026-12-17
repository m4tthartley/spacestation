//
//  Created by Matt Hartley on 15/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include <core/core.h>
#include <core/sys.h>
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

void* WorkerThreadRoutine(void* data)
{
	state_t* state = GetState();

	pthread_t threadid = pthread_self();
	// print("thread %lu \n", threadid % 320);

	for (;;) {

		// pthread_mutex_lock(&startSignalMutex);
		// pthread_cond_wait(&startSignal, &startSignalMutex);
		// pthread_mutex_unlock(&startSignalMutex);

		sys_wait_for_sem(&state->workerThreadSignal);

#if 0
		int num = (int)((uint64_t)data);

		// sys_print("rendering...");
		renderer_t* rdr = GetRenderer();
		rdr->framebuffer[threadid % 320] = 0x0000FF;

		struct timespec time;
		time.tv_sec = 0;
		time.tv_nsec = 1000000;
		nanosleep(&time, NULL);
#endif

		// TODO: I think its possible for WaitForWorkerThreads to finish early
		// 		cause jobIndex get incremented but the job is still being done.
		// 		needs testing
		// for (;;) {
			int jobIndex = sys_atomic_add32(&state->threadJobIndex, 1);
			if (jobIndex < state->numThreadJobs) {
				thread_job_t job = state->threadJobs[jobIndex];
				job.routine(job.userData);

				sys_atomic_add32(&state->numThreadJobsDone, 1);
			// } else {
				// break;
			// }
		// }
				sys_post_sem(&state->workerThreadDoneSignal);
			}

		// print("done %i ", state->threadJobIndex);
	}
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

	for (;;) {
		int jobsDone = sys_atomic_read32(&state->numThreadJobsDone);
		// print("job index %i, num jobs %i \n", jobIndex, state->numThreadJobs);
		if (jobsDone < state->numThreadJobs) {
			sys_wait_for_sem(&state->workerThreadDoneSignal);
		} else {
			break;
		}
	}

	// print("jobs %i, %i \n", sys_atomic_read32(&state->numThreadJobsDone), state->numThreadJobs);
}

void RunWorkerThreads()
{
	state_t* state = GetState();

	// state->threadJobIndex = 0;
	// state->numThreadJobs = 4;
	StartWorkerThreads();
	WaitForWorkerThreads();

	ResetThreadJobs();
}

sys_thread_t threads[4];
void CreateWorkerThreads()
{
	// pthread_mutex_init(&startSignalMutex, NULL);
	// pthread_cond_init(&startSignal, NULL);
	state_t* state = GetState();

	sys_init_sem(&state->workerThreadSignal, 0);
	sys_init_sem(&state->workerThreadDoneSignal, 0);

	// static int numbers[] = { 1, 2, 3, 4 };
	for (int i=0; i<array_size(threads); ++i) {
		sys_create_thread(&threads[i], WorkerThreadRoutine, (void*)((uint64_t)i));
	}
}
