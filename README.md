# Producer–Consumer Project
## CS3502 – Operating Systems

This project implements the classic Producer–Consumer problem using:
* Shared memory
* Semaphores
* Two separate programs: producer and consumer

Producers create items and put them into a shared circular buffer.
Consumers remove items from the buffer.
Semaphores make sure that only one process modifies the buffer at a time and that the buffer never overflows or underflows.
