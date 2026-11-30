# In-Class Activity 29, Implementation 5

Three processes share one 20-slot circular buffer. The first process squares
each input and writes it into an empty slot. The second adds 10 in the same
slot. The third takes the square root and frees the slot after printing the
result. Shared semaphores track empty slots, squared values, and values ready
for the final stage. When all 20 slots are occupied, the first process waits.

## Build and run

```sh
make
./ICA29
./ICA29 burst
```

`make` builds `ICA29` from `temp.c`. Each run processes 50 items and prints
buffer occupancy as items are added.

- `./ICA29` uses random work delays of 0.9 to 1.1 seconds in all three stages.
- `./ICA29 burst` uses those same delays except on items 6 through 15. During
  those items, the square stage takes 0.3 seconds per item and the add-10 stage
  takes 1.8 seconds per item, so work accumulates in the shared buffer.
