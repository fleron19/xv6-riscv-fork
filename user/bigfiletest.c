#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/stat.h"

#define CHUNCK_SIZE 8192

int
write_all(int fd, char *buf, int n)
{
  int to_write = n;
  while (to_write != 0) {
    int res = write(fd, buf, to_write);
    if (res == -1) {
      return -1;
    }
    buf += res;
    to_write -= res;
  }
  return n;
}
int
read_exact(int fd, char *buf, uint64 len)
{
  uint64 total = 0;
  while (total < len) {
    int to_read =
      (len - total > CHUNCK_SIZE) ? CHUNCK_SIZE : (int)(len - total);
    int n = read(fd, buf + total, to_read);
    if (n <= 0) {
      return -1;
    }
    total += n;
  }
  return 0;
}

uint64
atou64(const char *s)
{
  uint64 n = 0;
  while ('0' <= *s && *s <= '9') {
    n = n * 10 + (*s++ - '0');
  }
  return n;
}

static uint64 rand_state = 1;

void
srand64(uint64 seed)
{
  rand_state = seed;
}

uint64
rand64(void)
{
  const uint64 a = 6364136223846793005ULL;
  const uint64 c = 1442695040888963407ULL;

  rand_state = a * rand_state + c;
  return rand_state;
}

void
create(char *argv[])
{
  int fd;
  fprintf(2, "Entered create mode\n");
  srand64((atou64(argv[4])));
  unlink(argv[2]);
  fd = open(argv[2], O_CREATE | O_RDWR);
  if (fd < 0) {
    fprintf(2, "File open error!\n");
    exit(1);
  }
  uint64 written = 0;
  uint64 to_write = atou64(argv[3]);
  char *buf = malloc(CHUNCK_SIZE);
  while (written < to_write) {
    for (int i = 0; i < CHUNCK_SIZE / 8; i++) {
      ((uint64 *)buf)[i] = rand64();
    }
    uint64 chunk = (to_write - written);

    if (chunk >= CHUNCK_SIZE) {
      int n = write_all(fd, buf, CHUNCK_SIZE);
      if (n == -1) {
        fprintf(2, "Write error!\n");
        free(buf);
        close(fd);
        exit(1);
      }
      written += n;
    } else {
      int n = write_all(fd, buf, chunk);
      if (n == -1) {
        fprintf(2, "Write error!\n");
        free(buf);
        close(fd);
        exit(1);
      }
      written += n;
    }
  }
  free(buf);
  fprintf(2, "File %s created succesfully!\n", argv[2]);
  close(fd);
}

void
check(char *argv[])
{
  int fd;
  fprintf(2, "Entered check mode\n");
  srand64((atou64(argv[4])));
  fd = open(argv[2], O_RDONLY);
  if (fd < 0) {
    fprintf(2, "File open error!\n");
    exit(1);
  }
  struct stat st;
  if (fstat(fd, &st) < 0) {
    fprintf(2, "Stats getting error!\n");
    close(fd);
    exit(1);
  }
  if (st.size < atou64(argv[3])) {
    fprintf(
      2,
      "Files do not match: different size. Real size is less than expected!\n");
    close(fd);
    exit(1);
  }
  if (st.size > atou64(argv[3])) {
    fprintf(
      2,
      "Files do not match: different size. Real size is bigger than expected!\n");
    close(fd);
    exit(1);
  }

  uint64 was_read = 0;
  uint64 to_read = atou64(argv[3]);
  char *read_buf = malloc(CHUNCK_SIZE);
  char *gen_buf = malloc(CHUNCK_SIZE);
  while (was_read < to_read) {
    for (int i = 0; i < CHUNCK_SIZE / 8; i++) {
      ((uint64 *)gen_buf)[i] = rand64();
    }
    uint64 chunk = (to_read - was_read);

    if (chunk >= CHUNCK_SIZE) {
      uint64 n = read(fd, read_buf, CHUNCK_SIZE);
      if (n != CHUNCK_SIZE) {
        fprintf(2, "Read error!\n");
        free(read_buf);
        free(gen_buf);
        close(fd);
        exit(1);
      }
      for (int j = 0; j < CHUNCK_SIZE; j++) {
        if (read_buf[j] == gen_buf[j]) {
          was_read++;
        } else {
          fprintf(2, "Files do not match: mismatch at %d!\n", (int)was_read);
          free(read_buf);
          free(gen_buf);
          close(fd);
          exit(1);
        }
      }
    } else {
      int n = read(fd, read_buf, chunk);
      if (n != chunk) {
        fprintf(2, "Read error!\n");
        free(read_buf);
        free(gen_buf);
        close(fd);
        exit(1);
      }

      for (int j = 0; j < chunk; j++) {
        if (read_buf[j] == gen_buf[j]) {
          was_read++;
        } else {
          fprintf(2, "Files do not match: mismatch at offset %d!\n",
                  (int)was_read);
          free(read_buf);
          free(gen_buf);
          close(fd);
          exit(1);
        }
      }
    }
  }
  free(gen_buf);
  free(read_buf);
  fprintf(2, "File %s fully matches!\n", argv[2]);
  close(fd);
}

void
corrupt(char *argv[])
{
  int ret_code = 0;
  char *buf = 0;
  fprintf(2, "Entered corrupt mode\n");
  int fd_read = open(argv[2], O_RDONLY);
  int fd_write = open(argv[2], O_RDWR);
  if (fd_read < 0 || fd_write < 0) {
    fprintf(2, "Error opening file\n");
    ret_code = 1;
    goto cleanup;
  }

  struct stat st;
  if (fstat(fd_read, &st) < 0) {
    fprintf(2, "Stats getting error!\n");
    ret_code = 1;
    goto cleanup;
  }
  if (st.size < atou64(argv[3])) {
    fprintf(
      2,
      "Files do not match: different size. Offset is bigger than file size!\n");
    ret_code = 1;
    goto cleanup;
  }
  buf = malloc(CHUNCK_SIZE);
  if (buf == 0) {
    fprintf(2, "Can't allocate enough memory for buffer\n");
    ret_code = 1;
    goto cleanup;
  }
  uint64 bias = atou64(argv[3]);
  uint64 n_chunks = bias / CHUNCK_SIZE;
  uint64 n_bytes_left = bias % CHUNCK_SIZE;

  for (uint64 i = 0; i < n_chunks; i++) {
    if (read_exact(fd_read, buf, CHUNCK_SIZE) == -1) {
      fprintf(2, "Error reading fd_read %d bytes", (int)CHUNCK_SIZE);
      ret_code = 1;
      goto cleanup;
    }
  }
  for (uint64 i = 0; i < n_chunks; i++) {
    if (read_exact(fd_write, buf, CHUNCK_SIZE) == -1) {
      fprintf(2, "Error reading fd_write %d bytes", (int)CHUNCK_SIZE);
      ret_code = 1;
      goto cleanup;
    }
  }

  if (n_bytes_left > 0) {
    if (read_exact(fd_read, buf, n_bytes_left) == -1) {
      fprintf(2, "Error reading fd_read %d bytes", (int)n_bytes_left);
      ret_code = 1;
      goto cleanup;
    }  
  }
  if (n_bytes_left > 0) {
    if (read_exact(fd_write, buf, n_bytes_left) == -1) {
      fprintf(2, "Error reading fd_write %d bytes", (int)n_bytes_left);
      ret_code = 1;
      goto cleanup;
    }
  }

  char byte;
  if (read(fd_read, &byte, 1) != 1) {
    fprintf(2, "Error reading byte\n");
    ret_code = 1;
    goto cleanup;
  }

  byte = ~byte;
  if (write(fd_write, &byte, 1) != 1) {
    fprintf(2, "Error writing byte\n");
    ret_code = 1;
    goto cleanup;
  }

  printf("Corrupted %s at offset %d: 0x%x -> 0x%x\n", argv[2], (int)bias,
         (uchar)~byte, (uchar)byte);

cleanup:
  free(buf);
  close(fd_read);
  close(fd_write);
  exit(ret_code);
}

int
main(int argc, char *argv[])
{
  if (argc < 2) {
    fprintf(2, "Too few arguments!\n");
    exit(1);
  }
  if (!strcmp(argv[1], "create")) {
    if (argc < 5) {
      fprintf(2, "Too few arguments!\n");
      exit(1);
    }

    if (argc > 5) {
      fprintf(2, "Too many arguments!\n");
      exit(1);
    }
    create(argv);
  } else if (!strcmp(argv[1], "check")) {
    if (argc < 5) {
      fprintf(2, "Too few arguments!\n");
      exit(1);
    }

    if (argc > 5) {
      fprintf(2, "Too many arguments!\n");
      exit(1);
    }
    check(argv);
  } else if (!strcmp(argv[1], "corrupt")) {
    if (argc < 4) {
      fprintf(2, "Too few arguments!\n");
      exit(1);
    }

    if (argc > 4) {
      fprintf(2, "Too many arguments!\n");
      exit(1);
    }
    corrupt(argv);
  } else {
    fprintf(2, "Wrong mode!\n");
    exit(1);
  }
  exit(0);
}
