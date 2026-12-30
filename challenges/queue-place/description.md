# The story

You have to buy one piece. You can pay the price of the sellers and have it at once. Or you wait at the price of the buyers, which is one tick lower. But other buyers were there before you, and you are at the end of the queue. If the price rises before it is your turn, you have waited for nothing. This place in the queue is one of the most important things in electronic trading, and many simulations get it wrong.

# What is already there

`market.h` has the struct `View`, the enum `Action`, and the costs. `View` has:

- `bid`: the best price of the buyers in ticks. At the beginning of a task, it is 0. The sellers are always one tick higher
- `bid_size`: how many pieces wait at this price, yours included
- `ask_size`: how many pieces the sellers offer
- `ahead`: how many pieces are before you, or -1 if you have no order
- `left`: how many events there are until the end of the task

# What to build

Write the class `Strategy`. One object is used for a whole day with 3,000 tasks. In each task, you buy one piece.

- `decide(view)` is called for each event until you have your piece. It returns one of three actions.

# The actions

- `Action::Wait`: do nothing. If you have an order, it keeps its place.
- `Action::Join`: go to the end of the queue at `bid`. If you already have an order, you lose its old place.
- `Action::Take`: buy at once for `bid` + 1, plus a fee of 0.1 ticks.

# What happens in the market

- Others join the queues, leave them, or trade. If somebody leaves who was before you, you move forward.
- If somebody sells at once and it is your turn, you buy for `bid`. This is the best that can happen.
- If all sellers are gone, the price rises by one tick. Your order is now too low and is cancelled, so `ahead` is -1.
- If all buyers are gone, the price falls by one tick.
- Sometimes there are more buyers for a while, and sometimes more sellers. You do not see this directly.
- After 250 events, you have to buy for `bid` + 1, plus the fee, plus 1 more tick.

# The result

The average price that you paid, in 1/100 ticks and with a minus. -60 is better than -80.

# Points

- 0 points: always wait in the queue.
- 100 points: a strategy that compares both queues. You can get more.

# What I will ask

- You are the fourth in the queue, and there are only two sellers left. What do you do?
- Your simulation says that you always get your piece when the price touches yours. What is wrong with that?
