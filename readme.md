# Bucket-Based Optimization for FM Graph Partitioning

## Project Overview
This project presents an **optimized implementation of the Fiduccia–Mattheyses (FM) graph partitioning algorithm** using a **bucket data structure** to significantly improve runtime performance.

By replacing linear searches with bucket-based gain management implemented via **doubly linked lists**, the algorithm achieves a dramatic speedup when processing large benchmark files.


## Objective
- Optimize the FM partitioning algorithm using a **bucket data structure**
- Efficiently manage nodes based on their **gain values**
- Preserve balance constraints between partitions
- Compare runtime performance **with and without buckets**


## Data Structure Changes

### `fmNode` (in `Part.h`)
Three new instance variables were added:

- **`Next`**: Pointer to the next node in the linked list (default: `NULL`)
- **`Previous`**: Pointer to the previous node in the linked list (default: `NULL`)
- **`isHead`**: Boolean flag indicating whether the node is the head of a linked list (default: `false`)

These attributes enable efficient insertion and removal of nodes inside bucket-linked lists.


### `fmPart` Class (in `Part.h`)
Four new methods were added:

- **`insertNodeIntoLinkedList(head, aNode)`**  
  Inserts `aNode` at the beginning of a linked list and returns the new head.

- **`removeNodeFromLinkedList(aNode)`**  
  Removes `aNode` from its current linked list.

- **`printLinkedList(head)`**  
  Prints all nodes in a linked list starting from `head`.

- **`printBucket()`**  
  Prints the complete bucket structure.

---

## Global Variables (in `Part.cpp`)

- **`bucketSize`**: Defines the total size of the bucket array
- **`bucket[]`**: Global array of linked lists, indexed by gain value
- **`maxIndex`**: Index pointing to the bucket containing nodes with the maximum gain

---

## Algorithm Modifications

### `computeGains()`
- Gain computation logic remains mostly unchanged
- After computing the gain of each node:
  - The node is inserted into the appropriate bucket using `insertNodeIntoLinkedList()`
  - `maxIndex` is updated accordingly
- At the end:
  - The node with the **maximum gain** is removed from the bucket
  - This node is returned as the selected move candidate


### `updateGains()`
- Nodes whose gains need updating are first **removed from the bucket**
- After recalculating their gains, nodes are **reinserted** into the appropriate bucket
- If a node’s new gain exceeds the previous maximum, `maxIndex` is updated

#### Balance Condition Handling
Among nodes with the maximum gain (stored at `bucket[maxIndex]`), only nodes that satisfy the **partition balance condition** are allowed to move.

- The algorithm traverses the linked list at `bucket[maxIndex]`
- The first node that satisfies both:
  - Maximum gain
  - Balance condition
  
  is selected as the movable node


## Performance Comparison

| Implementation | Runtime |
|---------------|---------|
| Without bucket | > 1 hour |
| With bucket | 12 seconds |

### Speedup
Using the bucket data structure improved the execution speed by **more than 315×**.

## Project Structure
```text
├── part.h              # Data structures and class definitions
├── part.cpp            # FM algorithm + bucket implementation
└── readme.md
```


## Conclusion
This optimization demonstrates the critical impact of **appropriate data structures** in algorithm design. By leveraging bucket-based gain management, the FM partitioning algorithm becomes practical even for large-scale inputs.


