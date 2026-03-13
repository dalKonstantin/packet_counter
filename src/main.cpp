#include <bcc/BPF.h>
#include <bcc/libbpf.h>
#include <bpf/bpf.h>
#include <bpf/libbpf.h>
#include <iostream>
#include <net/if.h>
#include <unistd.h>

int main(int argc, char **argv) {
  if (geteuid() != 0) {
    std::cerr << "Run with root privilegies or sudo\n";
    return 1;
  }
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <interface>\n";
    return 1;
  }

  struct bpf_object *obj = bpf_object__open_file("src/xdp_counter.bpf.o", nullptr);
  if (!obj)
    return 1;

  if (bpf_object__load(obj)) {
    return 1;
  }

  struct bpf_program *prog = bpf_object__find_program_by_name(obj, "count_packets");
  int prog_fd = bpf_program__fd(prog);
  int ifindex = if_nametoindex(argv[1]);

  bpf_xdp_attach(ifindex, prog_fd, 0, nullptr);

  int map_fd = bpf_object__find_map_fd_by_name(obj, "counters");

  while (true) {
    __u64 value;
    __u32 key = 0;
    bpf_map_lookup_elem(map_fd, &key, &value);
    std::cout << "\rPackets: " << value << std::flush;
    sleep(1);
  }
  return 0;
}
