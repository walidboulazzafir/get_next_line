*This project has been created as part of the 42 curriculum by wboulazz.*

# Get Next Line

## Description

`get_next_line` is a C function that returns one line per call from a file
descriptor. The returned line includes the terminating `\n`, except when the
end of the file is reached and the file does not end with a `\n`.
It returns `NULL` when there is nothing left to read or when an error occurs.

```c
char *get_next_line(int fd);
```

The goal of the project is to learn how to read from a file descriptor with
`read()`, manage dynamic memory without leaks, and use `static` variables to
keep state between function calls. The function works on regular files, on
standard input and on pipes, with any `BUFFER_SIZE`.

The bonus part adds support for several file descriptors at the same time,
using a single static variable.

Allowed external functions: `read`, `malloc`, `free`.

## Instructions

### Compilation

The buffer size is set at compile time with `-D BUFFER_SIZE=<n>`, where `<n>`
is any positive value. For example:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=1    get_next_line.c get_next_line_utils.c
cc -Wall -Wextra -Werror -D BUFFER_SIZE=9999 get_next_line.c get_next_line_utils.c
```

The project also compiles without the flag. In that case the default value
defined in `get_next_line.h` is used:

```bash
cc -Wall -Wextra -Werror get_next_line.c get_next_line_utils.c
```

### Compilation (bonus)

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line_bonus.c get_next_line_utils_bonus.c
```

The bonus also compiles without `-D BUFFER_SIZE`. The maximum number of
file descriptors handled, `MAX_FD` (default 1024), is defined in
`get_next_line_bonus.h` and can be overridden with `-D MAX_FD=<n>`.

### Usage

Include `get_next_line.h` (or `get_next_line_bonus.h`), call the function in
a loop, and free every line:

```c
int     fd;
char    *line;

fd = open("file.txt", O_RDONLY);
while ((line = get_next_line(fd)))
{
    printf("%s", line);
    free(line);
}
close(fd);
```

The caller owns each returned line and must free it.

With the bonus version, calls on different file descriptors can be
interleaved, and each one keeps its own reading state:

```c
line = get_next_line(fd_a);   /* next line of file A */
line = get_next_line(fd_b);   /* next line of file B */
line = get_next_line(fd_a);   /* the line after the first one of A */
```

### Files

- `get_next_line.c`: main function and the reading logic
- `get_next_line_utils.c`: helper functions (`ft_strlen`, `ft_strchr`, `ft_strjoin`)
- `get_next_line.h`: prototypes, includes and the default `BUFFER_SIZE`
- `get_next_line_bonus.c`, `get_next_line_utils_bonus.c`, `get_next_line_bonus.h`:
  the same code, extended to handle several file descriptors

## Algorithm

**The problem.** `read()` returns raw chunks of `BUFFER_SIZE` bytes and knows
nothing about lines. A chunk can end in the middle of a line or contain
several lines. The kernel moves the read position forward after each
`read()`, and `lseek()` is forbidden, so bytes already read cannot be read
again. Any bytes read past the end of the current line must therefore be kept
by the function itself until the next call.

**The solution.** A static variable, `read_line`, stores the bytes that were
read but not yet returned. A static variable keeps its value between calls,
which is exactly what is needed here. Each call to `get_next_line` does three
steps:

1. **Read (`ft_read_line`).** Allocate a buffer of `BUFFER_SIZE + 1` bytes.
   Loop: call `read()`, put a `'\0'` at `buf[bytes]` (since `read()` does not
   terminate its data), and append the buffer to the stored text with
   `ft_strjoin`. The loop stops for one of two reasons: the stored text
   contains a `\n`, or `read()` returned `0` (end of file). If `read()`
   returns `-1`, everything is freed and `NULL` is returned.
2. **Extract (`get_line`).** Copy the stored text up to and including the
   first `\n` into a newly allocated string. This is the line returned to the
   caller. If there is no `\n`, everything stored is the last line of the file.
3. **Update (`update_line`).** Build a new string containing only what comes
   after the first `\n`, free the old one, and store the new one. If there is
   no `\n`, nothing remains: the old string is freed and `NULL` is stored.

**End of file.** After reading, if the stored text is `NULL` or empty, there is
nothing left to return. The function frees it, sets the static pointer to
`NULL` and returns `NULL`. This check also handles the case where the last
line ended with a `\n`: `update_line` then leaves an empty string, which is
detected and freed on the next call. Without this check, an empty string would
be returned forever.

**Memory.** Every allocation has one owner. `ft_read_line` frees its buffer on
all paths and frees the old stored text each time it is replaced by a longer
one. On error paths the stored text is freed and the static pointer becomes
`NULL`, so a later call starts clean and nothing is freed twice.

### Bonus: several file descriptors

With a single static pointer, the leftover of one file would be mixed up with
the leftover of another. For example, a call on `fd_b` could return a line
from `fd_a`, because the stored text of `fd_a` already contains a `\n` and
`read()` is never called on `fd_b`.

The fix is to store one leftover per file descriptor, still with only one
static variable: a static array of pointers indexed by the fd.

```c
static char *read_line[MAX_FD];
```

- Static memory is zero-initialized, so every entry starts as `NULL`
  (nothing stored yet for that fd).
- `get_next_line` uses `read_line[fd]` everywhere the mandatory version used
  `read_line`. The three helper functions are unchanged, because they work on
  one string at a time.
- A bounds check, `fd < 0 || fd >= MAX_FD`, returns `NULL` instead of writing
  outside the array.

`MAX_FD` is 1024 by default. It is a deliberate limit of this design: a
table as large as the system limit (`ulimit -n` can be over a million) would
use several megabytes of static memory for a program that normally uses a few
file descriptors.

**Why this approach.**
- It reads as little as possible: reading stops as soon as the stored text
  contains a `\n`, instead of reading the whole file first.
- It works for any `BUFFER_SIZE`, from 1 up to very large values, because it
  never assumes that a chunk is a line.
- It is simple: one static variable and three small steps. The bonus only
  changes how the leftover is looked up.

**Trade-offs.**
- With a very small `BUFFER_SIZE` (for example 1), a long line needs many
  `read()` calls and many joins, because the stored text is copied each time.
  It is correct but slow.
- With a very large `BUFFER_SIZE`, each call allocates a large buffer, even
  for a short line.
- Every `ft_strjoin` copies the whole stored text, so a very long line costs
  more than linear time.
- In the bonus, file descriptors greater than or equal to `MAX_FD` are not
  supported.

## Resources

- [Local, global and static variables in C (codequoi)](https://www.codequoi.com/en/local-global-static-variables-in-c/#static-variables)
- [Handling a file by its descriptor in C (codequoi)](https://www.codequoi.com/en/handling-a-file-by-its-descriptor-in-c/)

### Use of AI

AI was used as a learning resource to explain new concepts, clarify C
programming topics, and improve my understanding of file descriptors, the
behavior of `read()`, static variables and memory management.