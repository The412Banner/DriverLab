// cmprobe [driver.so] [all] : dump the cooperative matrix support of a Vulkan driver (system loader, or DriverLab's libdlvkshim.so + DRIVERLAB_VK_DRIVER)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
static const char *ct(VkComponentTypeKHR t){switch((int)t){case 0:return"f16";case 1:return"f32";case 2:return"f64";case 3:return"s8";case 4:return"s16";case 5:return"s32";case 6:return"s64";case 7:return"u8";case 8:return"u16";case 9:return"u32";case 10:return"u64";case 1000141000:return"bf16";case 1000491002:return"e4m3";case 1000491003:return"e5m2";case 1000491000:return"s8packed";case 1000491001:return"u8packed";default:{static char b[32];snprintf(b,32,"?%d",t);return b;}}}
static const char *sc(VkScopeKHR s){switch(s){case 1:return"device";case 2:return"workgroup";case 3:return"subgroup";case 5:return"queuefamily";default:return"?";}}
int main(int argc,char**argv){ setvbuf(stdout,0,_IONBF,0);
  PFN_vkGetInstanceProcAddr gipa=0; void*h;
  if(argc>1){h=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL); if(!h){printf("dlopen %s\n",dlerror());return 1;} gipa=(PFN_vkGetInstanceProcAddr)dlsym(h,"vk_icdGetInstanceProcAddr"); if(!gipa)gipa=(PFN_vkGetInstanceProcAddr)dlsym(h,"vkGetInstanceProcAddr");}
  else {h=dlopen("libvulkan.so",RTLD_NOW); gipa=(PFN_vkGetInstanceProcAddr)dlsym(h,"vkGetInstanceProcAddr");}
  if(!gipa){printf("no gipa\n");return 1;}
  PFN_vkCreateInstance ci=(void*)gipa(0,"vkCreateInstance");
  VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,0,"cmprobe",1,0,0,VK_API_VERSION_1_3};
  const char*iext[]={"VK_KHR_get_physical_device_properties2"};
  VkInstanceCreateInfo ici={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,0,0,&ai,0,0,getenv("NOEXT")?0:1,iext};
  VkInstance inst; VkResult r=ci(&ici,0,&inst); if(r){printf("vkCreateInstance %d\n",r);return 1;}
  #define G(n) PFN_##n n=(PFN_##n)gipa(inst,#n)
  G(vkEnumeratePhysicalDevices);PFN_vkGetPhysicalDeviceProperties2 vkGetPhysicalDeviceProperties2=(void*)gipa(inst,"vkGetPhysicalDeviceProperties2KHR");G(vkEnumerateDeviceExtensionProperties);PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2=(void*)gipa(inst,"vkGetPhysicalDeviceFeatures2KHR");
  PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR cmp=(void*)gipa(inst,"vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR");
  uint32_t n=1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst,&n,&pd);
  VkPhysicalDeviceSubgroupProperties sg={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
  VkPhysicalDeviceSubgroupSizeControlProperties ssc={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES,&sg};
  VkPhysicalDeviceCooperativeMatrixPropertiesKHR cmpp={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_PROPERTIES_KHR,&ssc};
  VkPhysicalDeviceDriverProperties dp={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES,&cmpp};
  VkPhysicalDeviceProperties2 p2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,&dp};
  vkGetPhysicalDeviceProperties2(pd,&p2);
  printf("device %s  driver %s %s  api %u.%u.%u  drvver 0x%x\n",p2.properties.deviceName,dp.driverName,dp.driverInfo,VK_API_VERSION_MAJOR(p2.properties.apiVersion),VK_API_VERSION_MINOR(p2.properties.apiVersion),VK_API_VERSION_PATCH(p2.properties.apiVersion),p2.properties.driverVersion);
  printf("subgroup size %u, min %u max %u, maxComputeWorkgroupSubgroups %u, requiredSubgroupSizeStages 0x%x, sg stages 0x%x ops 0x%x\n",sg.subgroupSize,ssc.minSubgroupSize,ssc.maxSubgroupSize,ssc.maxComputeWorkgroupSubgroups,ssc.requiredSubgroupSizeStages,sg.supportedStages,sg.supportedOperations);
  printf("coopmat supported stages 0x%x\n",cmpp.cooperativeMatrixSupportedStages);
  uint32_t ne=0; vkEnumerateDeviceExtensionProperties(pd,0,&ne,0); VkExtensionProperties*e=calloc(ne,sizeof*e); vkEnumerateDeviceExtensionProperties(pd,0,&ne,e);
  printf("%u device extensions; matching:\n",ne);
  for(uint32_t i=0;i<ne;i++) if(strstr(e[i].extensionName,"ooperative")||strstr(e[i].extensionName,"QCOM")||strstr(e[i].extensionName,"float16")||strstr(e[i].extensionName,"bfloat")||strstr(e[i].extensionName,"8bit")||strstr(e[i].extensionName,"integer_dot")||strstr(e[i].extensionName,"shader_float8")||strstr(e[i].extensionName,"subgroup")||strstr(e[i].extensionName,"memory_model")) printf("  %s v%u\n",e[i].extensionName,e[i].specVersion);
  if(argc>2){printf("ALL:\n");for(uint32_t i=0;i<ne;i++)printf("  %s\n",e[i].extensionName);}
  VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM cv={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_CONVERSION_FEATURES_QCOM};
  VkPhysicalDeviceCooperativeMatrixFeaturesKHR cf={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR,&cv};
  VkPhysicalDeviceShaderBfloat16FeaturesKHR bf={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_BFLOAT16_FEATURES_KHR,&cf};
  VkPhysicalDeviceVulkan12Features v12={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&bf};
  VkPhysicalDeviceFeatures2 f2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&v12};
  vkGetPhysicalDeviceFeatures2(pd,&f2);
  printf("features: cooperativeMatrix %u robustBufferAccess %u | QCOM conversion %u | bf16 type %u dot %u coopmat %u | f16 %u int8 %u 8bitStorage %u vkMemoryModel %u\n",cf.cooperativeMatrix,cf.cooperativeMatrixRobustBufferAccess,cv.cooperativeMatrixConversion,bf.shaderBFloat16Type,bf.shaderBFloat16DotProduct,bf.shaderBFloat16CooperativeMatrix,v12.shaderFloat16,v12.shaderInt8,v12.storageBuffer8BitAccess,v12.vulkanMemoryModel);
  if(!cmp || !cf.cooperativeMatrix){printf("no cooperative matrix\n");return 0;}
  uint32_t c=0; r=cmp(pd,&c,0); printf("coop matrix configs: %u (r=%d)\n",c,r);
  VkCooperativeMatrixPropertiesKHR*cp=calloc(c,sizeof*cp); for(uint32_t i=0;i<c;i++)cp[i].sType=VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_KHR;
  cmp(pd,&c,cp);
  for(uint32_t i=0;i<c;i++) printf("  M%u N%u K%u  A %s B %s C %s R %s  sat %u scope %s\n",cp[i].MSize,cp[i].NSize,cp[i].KSize,ct(cp[i].AType),ct(cp[i].BType),ct(cp[i].CType),ct(cp[i].ResultType),cp[i].saturatingAccumulation,sc(cp[i].scope));
  return 0;}
