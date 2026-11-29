---
name: optimization-loop
description: "Start or resume the Philios optimization loop."
argument-hint: "A brief description of the optimization task."
user-invocable: true
disable-model-invocation: true
---
- Call the optimization loop with a brief description of the optimization task.
  For example:
  ```
  /optimization-loop "Optimize the sorting algorithm for large datasets."
  ```
- Pass the description to the `optimization-loop` agent to initiate or continue the optimization process.
- Return the result of the optimization loop.
