Our packets have 2 KB. If the producer builds a packet and then moves it into the queue, all of it is copied. The same happens again when the consumer takes it out. Instead, the producer should build the packet directly inside the queue, and the consumer should read it there.

# What to build

```
// Producer thread
T* claim();
void publish();

// Consumer thread
T* front();
void pop();
```

For the producer:

- `claim()` returns a pointer to the next free slot inside the queue, or `nullptr` if the queue is full. The producer then writes the element there. The consumer does not see it yet. If you call `claim` again before `publish`, you get the same slot.
- `publish()` makes the claimed slot visible to the consumer. It is now the newest element of the queue. It is only called after a `claim` that did not return `nullptr`.

For the consumer:

- `front()` returns a pointer to the oldest element, or `nullptr` if the queue is empty. The element stays in the queue. If you call `front` again before `pop`, you get the same element.
- `pop()` removes this element and gives its slot back to the producer. The pointer from `front` must not be used after that. It is only called after a `front` that did not return `nullptr`.

# The rules

- A claimed slot can still contain an old element. The producer has to overwrite it; the queue does not clear it.
- Everything from the earlier stages still works and can be mixed with the new functions. For example, `try_pop` can take out an element that was added with `publish`.

# Example

```
SpscQueue<Packet> q(2);
Packet* p = q.claim();
p->sequence = 7;
// not published yet
q.front()            -> nullptr
q.publish();
// the same slot as p, nothing was copied
q.front()->sequence  -> 7
q.pop();
q.front()            -> nullptr
```
