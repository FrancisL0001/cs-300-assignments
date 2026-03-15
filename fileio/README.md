Project 3: Caching I/O
======================

<!-- TODO: Fill this out. -->

## Design Overview

My functions are designed with 2 important added pieces of metadata:

```c
int cache_data[3]; // the first member being the cache's RW head, the second member the cache start in memory and the third the number of valid bytes in the cache
```
and 

```c
int dirty; // tells whether the cache is dirty or not
```



## Collaborators

None

## Extra Credit attempted

None

## Post-project form

Don't forget to fill out the post-project form!  See the handout for
the link.
