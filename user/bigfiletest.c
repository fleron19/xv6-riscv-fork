#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

// bigfiletest create some.file 1024 1337
// bigfiletest corrupt some.file 512 1337
// create and corrupt params have the same meaning except argv[3] - size vs bias

#define CHUNCK_SIZE 8192

int
read_exact(int fd, char *buf, uint64 len)
{
  uint64 total = 0;
  while (total < len) {
    int to_read = (len - total > CHUNCK_SIZE) ? CHUNCK_SIZE : (int)(len - total);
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
    fprintf(2, "File open!\n");
    close(fd);
    exit(1);
  }
  uint64 written = 0;
  uint64 to_write = atou64(argv[3]);
  while (written < to_write) {
    char *buf = malloc(CHUNCK_SIZE);
    for (int i = 0; i < CHUNCK_SIZE / 8; i++) {
      ((uint64 *)buf)[i] = rand64();
    }
    uint64 chunk = (to_write - written);

    if (chunk >= CHUNCK_SIZE) {
      uint64 n = write(fd, buf, CHUNCK_SIZE);
      if (n != CHUNCK_SIZE) {
        fprintf(2, "Write error!\n");
        free(buf);
        close(fd);
        exit(1);
      }
      written += n;
    } else {
      int n = write(fd, buf, chunk);
      if (n != chunk) {
        fprintf(2, "Write error!\n");
        free(buf);
        close(fd);
        exit(1);
      }
      written += n;
    }

    free(buf);
  }
  fprintf(2, "File %s created succesfully!\n", argv[2]);
  close(fd);
}

void
check(char *argv[])
{
  fprintf(2, "Entered check mode\n");
  srand64((atou64(argv[4])));
}

void
corrupt(char *argv[])
{
  fprintf(2, "Entered corrupt mode\n");
  srand64((atou64(argv[4])));
  int fd_read = open(argv[2], O_RDONLY);
  int fd_write = open(argv[2], O_RDWR);
  if (fd_read < 0 || fd_write < 0) {
    fprintf(2, "Error opening file\n");
    close(fd_read);
    close(fd_write);
    exit(1);
  }

  char *buf = malloc(CHUNCK_SIZE);
  if (buf == 0) {
    fprintf(2, "Can't allocate enough memory for buffer\n");
    close(fd_read);
    close(fd_write);
    exit(1);
  }
  uint64 bias = atou64(argv[3]);
  uint64 n_chunks =  bias / CHUNCK_SIZE;
  uint64 n_bytes_left = bias % CHUNCK_SIZE;
 
  for (uint64 i = 0; i < n_chunks; i++) {
    read_exact(fd_read, buf, CHUNCK_SIZE);
  }
  for (uint64 i = 0; i < n_chunks; i++) {
    read_exact(fd_write, buf, CHUNCK_SIZE);
  }

  if (n_bytes_left > 0) {
    read_exact(fd_read, buf, n_bytes_left);
  }
  if (n_bytes_left > 0) {
    read_exact(fd_write, buf, n_bytes_left);
  }

  char byte;
  if (read(fd_read, &byte, 1) != 1) {
    fprintf(2, "Error reading byte\n");
    free(buf);
    close(fd_read);
    close(fd_write);
    exit(1);
  }

  byte = ~byte;
  if (write(fd_read, &byte, 1) != 1) {
    fprintf(2, "Error writing byte\n");
    free(buf);
    close(fd_read);
    close(fd_write);
    exit(1);
  }

  printf("Corrupted %s at offset %d: 0x%x -> 0x%x\n",
         argv[2], (int)bias, (uchar)~byte, (uchar)byte);
  
  free(buf);
  close(fd_read);
  close(fd_write);
}

int
main(int argc, char *argv[])
{
  if (argc < 5) {
    fprintf(2, "Too few arguments!\n");
    exit(0);
  }

  if (argc > 5) {
    fprintf(2, "Too many arguments!\n");
    exit(0);
  }

  if (!strcmp(argv[1], "create"))
    create(argv);
  else if (!strcmp(argv[1], "check"))
    check(argv);
  else if (!strcmp(argv[1], "corrupt"))
    corrupt(argv);
  else
    fprintf(2, "Wrong mode!\n");
  exit(0);
}
