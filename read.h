#ifndef READ_H
#define READ_H

#include <libxfce4panel/libxfce4panel.h>
#include <nvml.h>

typedef struct {
  guint32 cpu_load;
  guint32 ram_total;
  guint32 ram_free;
  guint32 swap_total;
  guint32 swap_free;
  guint32 net_rx;
  guint32 net_tx;
  guint32 gpu_load;
  guint32 vram_free;
  guint32 vram_total;
  guint32 disk_read;
  guint32 disk_write;
  guint32 battery_level;
} SysLoad;

void read_cpu(SysLoad* load) {
  static guint64 old_total = 0, old_used = 0;
  FILE* fd = fopen("/proc/stat", "r");
  if (!fd) {
    return;
  }
  guint64 user = 0, unice = 0, usystem = 0, idle = 0, iowait = 0, irq = 0,
          softirq = 0, guest = 0;
  int nb_read =
      fscanf(fd, "%*s %lu %lu %lu %lu %lu %lu %lu %*u %lu", &user, &unice,
             &usystem, &idle, &iowait, &irq, &softirq, &guest);
  fclose(fd);
  if (nb_read <= 4)
    iowait = 0;
  if (nb_read <= 5)
    irq = 0;
  if (nb_read <= 6)
    softirq = 0;
  if (nb_read <= 7)
    guest = 0;
  guint64 used = user + unice + usystem + irq + softirq + guest;
  guint64 total = used + idle + iowait;
  if ((total - old_total) != 0) {
    load->cpu_load =
        (100 * (double)(used - old_used)) / (double)(total - old_total);
  } else {
    load->cpu_load = 0;
  }
  old_used = used;
  old_total = total;
}

void read_mem(SysLoad* load) {
  FILE* fd = fopen("/proc/meminfo", "r");
  if (!fd)
    return;
  char line[256];
  guint64 mem_total = 0;
  guint64 mem_free = 0;
  guint64 swap_total = 0;
  guint64 swap_free = 0;
  while (fgets(line, sizeof(line), fd)) {
    if (sscanf(line, "MemTotal: %lu", &mem_total) == 1)
      continue;
    if (sscanf(line, "MemAvailable: %lu", &mem_free) == 1)
      continue;
    if (sscanf(line, "SwapTotal: %lu", &swap_total) == 1)
      continue;
    if (sscanf(line, "SwapFree: %lu", &swap_free) == 1)
      continue;
  }
  fclose(fd);
  load->ram_free = mem_free;
  load->swap_free = swap_free;
  load->ram_total = mem_total;
  load->swap_total = swap_total;
}

void read_net(SysLoad* load) {
  static guint64 old_rx = 0, old_tx = 0, old_time = 0;
  FILE* fd = fopen("/proc/net/dev", "r");
  if (!fd)
    return;
  char line[256];
  guint64 rx = 0, tx = 0;
  fgets(line, sizeof(line), fd);
  fgets(line, sizeof(line), fd);
  while (fgets(line, sizeof(line), fd)) {
    char iface[32];
    guint64 r1, r2, r3, r4, r5, r6, r7, r8;
    guint64 t1, t2, t3, t4, t5, t6, t7, t8;
    if (sscanf(line,
               "%31s %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu "
               "%lu %lu",
               iface, &r1, &r2, &r3, &r4, &r5, &r6, &r7, &r8, &t1, &t2, &t3,
               &t4, &t5, &t6, &t7, &t8) >= 17) {
      if (strcmp(iface, "lo") == 0)
        continue;
      rx += r1;
      tx += t1;
    }
  }
  fclose(fd);
  guint64 now = g_get_monotonic_time();
  double dt = (old_time == 0) ? 1.0 : (now - old_time) / 1000000.0;
  load->net_rx = (rx - old_rx) / 1024.0 / dt;
  load->net_tx = (tx - old_tx) / 1024.0 / dt;
  if (load->net_rx < 10) {
    load->net_rx = 0;
  }
  if (load->net_tx < 10) {
    load->net_tx = 0;
  }
  old_rx = rx;
  old_tx = tx;
  old_time = now;
}

void read_gpu(SysLoad* load) {
  static gboolean nvml_initialized = FALSE;
  static nvmlDevice_t nv_device;
  if (!nvml_initialized) {
    if (nvmlInit() == NVML_SUCCESS) {
      if (nvmlDeviceGetHandleByIndex(0, &nv_device) == NVML_SUCCESS) {
        nvml_initialized = TRUE;
      } else {
        nvmlShutdown();
      }
    }
  }
  load->gpu_load = 0;
  load->vram_free = 1;
  load->vram_total = 1;
  if (nvml_initialized) {
    nvmlUtilization_t utilization;
    if (nvmlDeviceGetUtilizationRates(nv_device, &utilization) ==
        NVML_SUCCESS) {
      load->gpu_load = utilization.gpu;
    }
    nvmlMemory_t memory;
    if (nvmlDeviceGetMemoryInfo(nv_device, &memory) == NVML_SUCCESS) {
      load->vram_free = memory.free / 1024;
      load->vram_total = memory.total / 1024;
    }
  }
}

void read_disk(SysLoad* load) {
  static guint64 old_read = 0, old_write = 0, old_time = 0;
  FILE* fd = fopen("/proc/diskstats", "r");
  if (fd == NULL)
    return;

  guint64 total_read = 0;
  guint64 total_write = 0;

  char line[512];
  while (fgets(line, sizeof(line), fd)) {
    guint64 r1, r2, r3, r4, w1, w2, w3, w4;
    int major;
    int minor;
    char name[64];

    if (sscanf(line, "%d %d %63s %lu %lu %lu %lu %lu %lu %lu %lu", &major,
               &minor, name, &r1, &r2, &r3, &r4, &w1, &w2, &w3, &w4) < 11)
      continue;
    if (strncmp(name, "loop", 4) == 0)
      continue;
    if (strncmp(name, "ram", 3) == 0)
      continue;
    if (strchr(name, 'p') != NULL)
      continue;

    char spath[256];
    snprintf(spath, sizeof(spath), "/sys/class/block/%s/queue/hw_sector_size",
             name);
    FILE* sf = fopen(spath, "r");
    guint sz = 512;
    if (sf) {
      unsigned int val = 0;
      fscanf(sf, "%u", &val);
      if (val > 0)
        sz = val;
      fclose(sf);
    }
    total_read += r3 * sz;
    total_write += w3 * sz;
  }
  fclose(fd);

  guint64 now = g_get_monotonic_time();
  double dt = (old_time == 0) ? 1.0 : (now - old_time) / 1000000.0;
  load->disk_read = (total_read - old_read) / 1024.0 / dt;
  load->disk_write = (total_write - old_write) / 1024.0 / dt;
  old_read = total_read;
  old_write = total_write;
  old_time = now;
}

void read_battery(SysLoad* load) {
  load->battery_level = 0;
  GDir* dir = g_dir_open("/sys/class/power_supply", 0, NULL);
  if (!dir)
    return;

  const gchar* name;
  while ((name = g_dir_read_name(dir))) {
    if (g_str_has_prefix(name, "BAT")) {
      char path[256];
      snprintf(path, sizeof(path), "/sys/class/power_supply/%s/capacity", name);
      FILE* fd = fopen(path, "r");
      if (fd) {
        if (fscanf(fd, "%u", &load->battery_level) == 1) {
          fclose(fd);
          break;
        }
        fclose(fd);
      }
    }
  }
  g_dir_close(dir);
}

void read_all(SysLoad* load) {
  read_cpu(load);
  read_mem(load);
  read_net(load);
  read_gpu(load);
  read_disk(load);
  read_battery(load);
}

#endif
