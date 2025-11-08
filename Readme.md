# User-Level Thread Library

This project implements a **User-Level Thread Library** for Linux in **C**, providing features such as preemption, locks, condition variables, semaphores, a scheduler, timers, and a multi-level priority queue. It ensures synchronization for real-world concurrent programs, forming a complete autonomous library for thread creation and management.  
Sample test programs utilizing this library are also included with the design document and source code.

---

## Introduction

This document explains the internal working of the thread library and the collaboration between its components. A **collaboration diagram** (refer to the PDF in the `documentation/` folder) illustrates the flow of control among key functions.

### Core Components

#### 1. Scheduler()
The **scheduler** selects the highest-priority job available in the queue. Once a job is chosen, it is removed from the queue and given CPU time for a fixed time slice.  
If the thread is resuming, the scheduler restores its context using `longjmp()`. If it is executing for the first time, it calls `increment_stack()` to allocate stack space and invoke the user thread.  

A global array `pQueue[128]` maintains 128 priority queues. Each level tracks the number of threads queued. The scheduler scans from high to low priority to select the next thread to execute.

---

#### 2. Timer Handler()
The **timer handler** manages preemption using the `SIGVTALRM` interrupt. When a thread’s time slice (10ms) expires, the handler:
- Saves the context of the current thread.
- Invokes the scheduler to select the next thread.

It is configured with the `SA_NOMASK` flag to allow nested interrupts. Timer signals are blocked/unblocked as needed for synchronization.

---

#### 3. Increment Stack()
This function executes every time a thread runs for the first time.  
It:
- Advances the stack by 10,000 bytes.
- Calls the user-defined thread function.
- On thread exit, performs a `longjmp()` back to the scheduler instead of returning normally.

If any threads were waiting for this thread’s completion (via `t_join()`), they are moved to the ready queue.

---

#### 4. Disable Timer() and Enable Timer()
To ensure atomicity during critical operations, the thread system disables interrupts (via `sigprocmask` with `SIG_BLOCK`) before modifying shared data structures.  
After completing critical operations, interrupts are re-enabled (via `SIG_UNBLOCK`).

---

## Thread System Design and Flow

1. **Program Start**  
   Execution begins in the user program’s `main()`, which calls `t_start()`.

2. **Initialization (t_start)**  
   Allocates memory for internal data structures such as priority queues and current thread context.  
   Initializes the timer interval and creates the first thread via `t_fork()`.  
   Control is then passed to the **scheduler**, which runs until all queues are empty.

3. **Thread Creation (t_fork)**  
   Checks if the new thread’s priority is higher than the currently running thread.  
   - If yes, preemption occurs immediately.  
   - Otherwise, the new thread is placed into the appropriate queue.

4. **Scheduler Setup**  
   The scheduler saves its context and allocates stack space via `sitbottom()`, which reserves stack memory for the thread system (`50 * 5000` integers).  
   This reserved stack remains valid until the scheduler terminates.

5. **Thread Execution**  
   The scheduler picks a thread from the highest non-empty priority queue.  
   If it’s a new thread, `increment_stack()` is called to set up the stack and execute the thread function.

6. **Yielding and Context Switching**  
   When a thread yields or its time slice expires, its context is saved and control is transferred to the scheduler.

---

## Synchronization Primitives

### 1. Condition Variables
Each condition variable is associated with a lock and a **waiters queue**.
- `t_wait()` releases the lock, saves the thread’s context, and adds it to the queue.
- `t_signal()` checks the queue; if any waiting threads exist, one is moved to the ready queue and reacquires the lock. Otherwise, the signal is lost.

### 2. Locks
Locks are implemented using a simple flag (0 = unlocked, 1 = locked).
- When a thread attempts to acquire a lock that’s already held, it busy-waits.
- Once available, interrupts are masked, the lock is acquired, and the thread proceeds.
- On release, interrupts are unmasked.

### 3. Semaphores
Semaphores are implemented as counting semaphores with a value, ID, and waiters queue.
- **Semaphore_P()** decrements the counter. If it’s zero, the thread is blocked.
- **Semaphore_V()** increments the counter or wakes a waiting thread if any exist.

---

## Important Features

- **Preemption:**  
  Higher-priority threads preempt lower-priority ones automatically.

- **Scheduling:**  
  Implements both **priority-based** and **round-robin** scheduling.

- **Multi-Level Priority Queues:**  
  Achieves **O(1)** lookup for highest-priority threads.

- **Critical Section Protection:**  
  Disables interrupts during critical code sections to prevent inconsistency.

- **Synchronization Mechanisms:**  
  Includes semaphores, locks, and condition variables to handle classic problems like Producer-Consumer, Bridge, and Elevator.

---

## Design Decisions

### Timing
- **Time Slice:** 10ms per thread.
- **Rationale:**  
  Shorter than 1ms was inefficient (due to OS overhead), and longer intervals reduced responsiveness.  
  10ms provided a balanced tradeoff for CPU-bound workloads.

### Context Switch Triggers
Context switches occur when:
1. A higher-priority thread is created.  
2. A time slice expires.  
3. A thread exits.  
4. A thread yields.  
5. A thread waits on a condition variable.  
6. Semaphore P/V operations occur.

### Interrupt Handling
Interrupts (e.g., from the timer) can occur at any point, potentially corrupting shared state.  
To prevent this:
- The timer interrupt is disabled when modifying shared structures (e.g., ready queue).
- Re-enabled after completion.

---

## Stack Management

Stack management was one of the most challenging aspects. The flow is as follows:

1. `t_start()` allocates system memory and returns.
2. `Scheduler()` calls `sitbottom()` to reserve stack space (50 × 5000 bytes).
3. Each new thread advances the stack by `5000 * threadCount` to ensure isolation.
4. `increment_stack()` sets up stack space for each thread.
5. Since threads never return normally (they `longjmp()` to scheduler), previous stack frames remain intact.

This design ensures that the stack of active threads is preserved and not corrupted.

---

## Assumptions

- The system supports **up to 50 threads** by default.  
  This can be increased by modifying the constant in `sitbottom()`.
- If more than 50 threads are created, stack corruption may occur unless the allocation is expanded.

This approach allows the user to know the available stack space in advance and prevents runtime crashes due to insufficient memory allocation.

---

## Summary

This user-level thread library provides:
- A fully functional preemptive multithreading environment.
- Priority-based scheduling and round-robin execution.
- Synchronization primitives (locks, semaphores, condition variables).
- Stack-safe design and robust context management.

It serves as a foundation for understanding how modern operating systems handle thread scheduling, synchronization, and context management at the user level.

---

## Authors

- **Anshuman Dave (231EE107)**  
- **Soham Palkrit (231EE142)**  
- **Edra Adhitya (231EE219)**  

**Language:** C  
**Platform:** Linux  
**License:** Open for educational and research purposes.
