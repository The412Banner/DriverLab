// kgslprobe: dump every KGSL property the A850 kernel driver answers (read-only queries).
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
struct kgsl_device_getproperty { unsigned int type; void *value; size_t sizebytes; };
#define KGSL_IOC_TYPE 0x09
#define IOCTL_KGSL_DEVICE_GETPROPERTY _IOWR(KGSL_IOC_TYPE, 0x2, struct kgsl_device_getproperty)
struct kgsl_devinfo { unsigned int device_id, chip_id, mmu_enabled; unsigned long gmem_gpubaseaddr; unsigned int gpu_id; size_t gmem_sizebytes; };
static const char *name(unsigned t) {
  switch (t) {
  case 0x1: return "DEVICE_INFO"; case 0x2: return "DEVICE_SHADOW"; case 0x3: return "DEVICE_POWER"; case 0x4: return "SHMEM";
  case 0x6: return "MMU_ENABLE"; case 0x7: return "INTERRUPT_WAITS"; case 0x8: return "VERSION"; case 0xE: return "PWRCTRL";
  case 0x13: return "UCHE_GMEM_VADDR"; case 0x14: return "SP_GENERIC_MEM"; case 0x15: return "UCODE_VERSION"; case 0x16: return "GPMU_VERSION";
  case 0x17: return "HIGHEST_BANK_BIT"; case 0x18: return "DEVICE_BITNESS"; case 0x19: return "DEVICE_QDSS_STM"; case 0x1A: return "MIN_ACCESS_LENGTH";
  case 0x1B: return "UBWC_MODE"; case 0x20: return "DEVICE_QTIMER"; case 0x23: return "SECURE_BUFFER_ALIGNMENT"; case 0x24: return "SECURE_CTXT_SUPPORT";
  case 0x25: return "SPEED_BIN"; case 0x26: return "GAMING_BIN"; case 0x27: return "QUERY_CAPABILITIES"; case 0x29: return "GPU_MODEL";
  case 0x2A: return "VK_DEVICE_ID"; case 0x2B: return "IS_LPAC_ENABLED"; case 0x2C: return "GPU_VA64_SIZE"; case 0x2D: return "IS_RAYTRACING_ENABLED";
  case 0x2E: return "IS_FASTBLEND_ENABLED"; case 0x2F: return "UCHE_TRAP_BASE"; case 0x30: return "IS_AQE_ENABLED"; case 0x31: return "GPU_SECURE_VA_SIZE";
  case 0x32: return "GPU_SECURE_VA_INUSE"; case 0x33: return "DCVS_PROFILE"; case 0x38: return "IS_MALU_ENABLED"; default: return "?"; }
}
int main(void) {
  int fd = open("/dev/kgsl-3d0", O_RDWR);
  if (fd < 0) { perror("open"); return 1; }
  struct kgsl_devinfo di; memset(&di, 0, sizeof di);
  struct kgsl_device_getproperty gp = { 0x1, &di, sizeof di };
  if (!ioctl(fd, IOCTL_KGSL_DEVICE_GETPROPERTY, &gp))
    printf("DEVICE_INFO device_id=%u chip_id=0x%08x mmu=%u gmem_base=0x%lx gpu_id=%u gmem_size=%zu (%.2f MiB)\n",
           di.device_id, di.chip_id, di.mmu_enabled, di.gmem_gpubaseaddr, di.gpu_id, di.gmem_sizebytes, di.gmem_sizebytes / 1048576.0);
  for (unsigned t = 2; t <= 0x40; t++) {
    if (t == 0x27 || t == 0x28) continue; /* need input structs */
    static const size_t sizes[] = { 4, 8, 16, 32, 64 };
    for (unsigned s = 0; s < 5; s++) {
      uint8_t buf[64]; memset(buf, 0, sizeof buf);
      struct kgsl_device_getproperty q = { t, buf, sizes[s] };
      if (!ioctl(fd, IOCTL_KGSL_DEVICE_GETPROPERTY, &q)) {
        printf("0x%02x %-24s size %2zu:", t, name(t), sizes[s]);
        if (t == 0x29) printf(" \"%.*s\"", (int)sizes[s], (char *)buf);
        for (unsigned i = 0; i < sizes[s]; i += 4) printf(" %08x", *(uint32_t *)(buf + i));
        printf("\n"); break;
      }
    }
  }
  close(fd); return 0;
}
