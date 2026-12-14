// mmtest [shim.so] MODE PA PB PC : run mm16.comp once (one subgroup), print D and compare with CPU
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include "mm16_spv.h"
#define CK(x) do { VkResult r_ = (x); if (r_) { printf("FAIL %s = %d\n", #x, r_); exit(1); } } while (0)
static PFN_vkGetInstanceProcAddr gipa; static VkInstance inst; static VkDevice dev;
#define G(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
static float fa(int p, int r, int c, int cols) {
  switch (p) { case 0: return 0; case 1: return (c == (r % cols)) ? 1 : 0; case 2: return (float)(r * cols + c); case 3: return 1;
  case 4: return (float)(r + 1); case 5: return (float)(c + 1); default: return 0; } }
int main(int argc, char **argv) {
  setvbuf(stdout, 0, _IONBF, 0);
  int ai = 1; void *h;
  if (argc > 1 && strstr(argv[1], ".so")) { h = dlopen(argv[1], RTLD_NOW); gipa = dlsym(h, "vkGetInstanceProcAddr"); ai = 2; }
  else { h = dlopen("libvulkan.so", RTLD_NOW); gipa = dlsym(h, "vkGetInstanceProcAddr"); }
  int mode = argc > ai ? atoi(argv[ai]) : 0, pa = argc > ai+1 ? atoi(argv[ai+1]) : 1, pb = argc > ai+2 ? atoi(argv[ai+2]) : 2, pc = argc > ai+3 ? atoi(argv[ai+3]) : 0;
  PFN_vkCreateInstance ci = (void *)gipa(0, "vkCreateInstance");
  VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO, 0, "mm", 1, 0, 0, VK_API_VERSION_1_3 };
  VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, 0, 0, &app };
  CK(ci(&ici, 0, &inst));
  G(vkEnumeratePhysicalDevices); G(vkCreateDevice); G(vkGetDeviceQueue); G(vkGetPhysicalDeviceMemoryProperties);
  uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
  float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 0, 0, 0, 1, &prio };
  VkPhysicalDeviceCooperativeMatrixFeaturesKHR cmf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR, 0, 1, 0 };
  VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &cmf };
  v12.shaderFloat16 = 1; v12.shaderInt8 = 1; v12.storageBuffer8BitAccess = 1; v12.vulkanMemoryModel = 1;
  VkPhysicalDeviceVulkan11Features v11 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &v12 }; v11.storageBuffer16BitAccess = 1;
  const char *ext[] = { "VK_KHR_cooperative_matrix" };
  VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v11, 0, 1, &qci, 0, 0, 1, ext };
  CK(vkCreateDevice(pd, &dci, 0, &dev));
  PFN_vkGetDeviceProcAddr gdpa = (void *)gipa(inst, "vkGetDeviceProcAddr");
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory);
  D(vkCreateShaderModule); D(vkCreateDescriptorSetLayout); D(vkCreatePipelineLayout); D(vkCreateComputePipelines);
  D(vkCreateDescriptorPool); D(vkAllocateDescriptorSets); D(vkUpdateDescriptorSets); D(vkCreateCommandPool);
  D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer); D(vkCmdBindPipeline); D(vkCmdBindDescriptorSets);
  D(vkCmdDispatch); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkQueueWaitIdle);
  VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  VkBuffer buf[4]; void *map[4]; const int sizes[4] = { 64 * 16, 16 * 16, 64 * 16, 64 * 16 };
  for (int i = 0; i < 4; i++) {
    VkBufferCreateInfo bci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, 0, 0, sizes[i] * 2, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT };
    CK(vkCreateBuffer(dev, &bci, 0, &buf[i])); VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, buf[i], &mr);
    uint32_t t = 0; for (; t < mp.memoryTypeCount; t++) if ((mr.memoryTypeBits & (1u << t)) && (mp.memoryTypes[t].propertyFlags & 6) == 6) break;
    VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, t }; VkDeviceMemory m;
    CK(vkAllocateMemory(dev, &mai, 0, &m)); CK(vkBindBufferMemory(dev, buf[i], m, 0)); CK(vkMapMemory(dev, m, 0, mr.size, 0, &map[i]));
  }
  _Float16 *A = map[0], *B = map[1], *C = map[2], *Dm = map[3];
  for (int r = 0; r < 64; r++) for (int k = 0; k < 16; k++) A[r * 16 + k] = fa(pa, r, k, 16);
  for (int k = 0; k < 16; k++) for (int c = 0; c < 16; c++) B[k * 16 + c] = fa(pb, k, c, 16);
  for (int r = 0; r < 64; r++) for (int c = 0; c < 16; c++) C[r * 16 + c] = fa(pc, r, c, 16);
  for (int i = 0; i < 1024; i++) Dm[i] = -7;
  VkShaderModuleCreateInfo smi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, 0, 0, sizeof(mm16_spv), mm16_spv }; VkShaderModule sm;
  CK(vkCreateShaderModule(dev, &smi, 0, &sm));
  VkDescriptorSetLayoutBinding bd[4]; for (int i = 0; i < 4; i++) bd[i] = (VkDescriptorSetLayoutBinding){ i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT };
  VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, 0, 0, 4, bd }; VkDescriptorSetLayout dsl; CK(vkCreateDescriptorSetLayout(dev, &dli, 0, &dsl));
  VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, 0, 0, 1, &dsl }; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, 0, &pl));
  VkSpecializationMapEntry me = { 0, 0, 4 }; VkSpecializationInfo si = { 1, &me, 4, &mode };
  VkComputePipelineCreateInfo cpi = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, 0, 0, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", &si }, pl };
  VkPipeline pipe; CK(vkCreateComputePipelines(dev, 0, 1, &cpi, 0, &pipe));
  VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4 }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, 0, 0, 1, 1, &ps }; VkDescriptorPool dp; CK(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
  VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, 0, dp, 1, &dsl }; VkDescriptorSet ds; CK(vkAllocateDescriptorSets(dev, &dai, &ds));
  VkDescriptorBufferInfo dbi[4]; VkWriteDescriptorSet w[4];
  for (int i = 0; i < 4; i++) { dbi[i] = (VkDescriptorBufferInfo){ buf[i], 0, VK_WHOLE_SIZE }; w[i] = (VkWriteDescriptorSet){ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0, &dbi[i] }; }
  vkUpdateDescriptorSets(dev, 4, w, 0, 0);
  VkCommandPoolCreateInfo cpci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, 0, 0, 0 }; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpci, 0, &cp));
  VkCommandBufferAllocateInfo cbai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, cp, 0, 1 }; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbai, &cb));
  VkCommandBufferBeginInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; CK(vkBeginCommandBuffer(cb, &cbi));
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0);
  vkCmdDispatch(cb, 1, 1, 1); CK(vkEndCommandBuffer(cb));
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkSubmitInfo sub = { VK_STRUCTURE_TYPE_SUBMIT_INFO, 0, 0, 0, 0, 1, &cb }; CK(vkQueueSubmit(q, 1, &sub, 0)); CK(vkQueueWaitIdle(q));
  int bad = 0; printf("D (rows 0-7, and 63), want in [] where different:\n");
  for (int r = 0; r < 64; r++) {
    int show = r < 8 || r == 63;
    if (show) printf("r%02d:", r);
    for (int c = 0; c < 16; c++) {
      float want = fa(pc, r, c, 16);
      if (mode != 1) for (int k = 0; k < 16; k++) want += fa(pa, r, k, 16) * fa(pb, k, c, 16);
      float got = Dm[r * 16 + c];
      if (got != want) bad++;
      if (show) { if (got == want) printf(" %5g", got); else printf(" %5g[%g]", got, want); }
    }
    if (show) printf("\n");
  }
  printf("mismatches %d / 1024\n", bad);
  return 0;
}
