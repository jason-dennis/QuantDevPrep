# The story

An exchange sends its data in numbered packets. Because packets can get lost, it sends each one twice, on line A and on line B. You take the one that comes first. But if packet 7 is missing and packet 8 is here, you must not use 8 yet, because the order of the packets is important. Now everything waits. Maybe 7 is still coming on the other line. Maybe it is lost on both.

# What is already there

`market.h` has the struct `Gap`, the enum `Action`, and the costs. All times are in microseconds. The market already puts the packets in order and removes the second copies. It calls you only when something is missing. `Gap` has:

- `time`: now
- `missing`: the number of the first packet that is missing
- `since`: when the waiting for it began
- `waiting`: how many packets are already here and cannot be used
- `last_a`, `last_b`: the highest number that has arrived on each line
- `time_a`, `time_b`: when the last packet arrived on each line
- `asked`: whether you have already asked for this packet

# What to build

Write the class `Strategy`. A new object is created for each day. A day has 200,000 packets.

- `on_gap(gap)` is called for each packet that arrives while something is missing. It returns one of three actions.

# The actions

- `Action::Wait`: do nothing now.
- `Action::Ask`: the exchange sends everything again that is missing until now, up to the highest number that has arrived. The answer comes after about 200 to 500 microseconds. This costs 150. You may not ask if `asked` is already true.
- `Action::Skip`: go on without this packet. Your data is then wrong for a while, so this costs 4,000.

# How the lines work

- Line B is slower than line A. How much is different every day, and it changes a bit over the day.
- Packets can overtake each other, also on the same line.
- Each line loses single packets. Sometimes it loses many within a short time. And rarely, it is completely dead for a while.
- The packets often come in groups.

# The result

All delays of packets that had to wait, plus all costs, divided by the number of packets. It has a minus, so -5 is better than -10.

# Points

- 0 points: ask at once for each missing packet.
- 100 points: a strategy that watches both lines. You can get more.

# What I will ask

- How do you know that a packet is lost on line B, and not only late?
- Line B is dead, and nobody has told you. How do you notice it?
