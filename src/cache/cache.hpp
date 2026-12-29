//
// Created by kisly on 26.12.2026.
//

#ifndef TESTENGINE_CACHE_HPP
#define TESTENGINE_CACHE_HPP

#include <cstdint>
#include <string_view>
#include <vulkan/vulkan.hpp>

namespace perEngine::cache {
constexpr uint32_t FNV_OFFSET_BASIS_32 = 0x811c9dc5U;
constexpr uint32_t FNV_PRIME_32 = 0x01000193U;

constexpr uint64_t FNV_OFFSET_BASIS_64 = 0xcbf29ce484222325ULL;
constexpr uint64_t FNV_PRIME_64 = 0x100000001b3ULL;

inline uint32_t fnv1a_hash_32(const std::string_view str) noexcept {
  uint32_t hash = FNV_OFFSET_BASIS_32;
  for (const char c : str) {
    hash ^= static_cast<uint8_t>(c);
    hash *= FNV_PRIME_32;
  }
  return hash;
}

inline uint64_t fnv1a_hash_64(const std::string_view str) noexcept {
  uint64_t hash = FNV_OFFSET_BASIS_64;
  for (const char c : str) {
    hash ^= static_cast<uint64_t>(c);
    hash *= FNV_PRIME_64;
  }
  return hash;
}

inline uint64_t hash_combine(uint64_t hash, const uint64_t val) noexcept {
  hash ^= val + 0x9e3779b97f4a7c15UL + (hash << 6) + (hash >> 2);
  return hash;
}

inline uint64_t fnv1a_hash_64(uint64_t value) noexcept {
  uint64_t hash = FNV_OFFSET_BASIS_64;

  for (int i = 0; i < 8; ++i) {
    const uint8_t byte = static_cast<uint8_t>((value >> (i * 8)) & 0xFF);
    hash ^= byte;
    hash *= FNV_PRIME_64;
  }

  return hash;
}

inline uint64_t hash_dset_layout(
    const vk::DescriptorSetLayoutCreateInfo &info) noexcept {

  uint64_t cache =
      fnv1a_hash_64(static_cast<VkDescriptorSetLayoutCreateFlags>(info.flags));

  cache = hash_combine(cache, fnv1a_hash_64(info.bindingCount));

  const auto *next = static_cast<const vk::BaseInStructure *>(info.pNext);
  const vk::DescriptorSetLayoutBindingFlagsCreateInfo *binding_flags_info =
      nullptr;

  while (next != nullptr) {
    if (next->sType ==
        vk::StructureType::eDescriptorSetLayoutBindingFlagsCreateInfo) {
      binding_flags_info = reinterpret_cast<
          const vk::DescriptorSetLayoutBindingFlagsCreateInfo *>(next);
      break;
    }
    next = next->pNext;
  }

  uint64_t bindings_hash = 0;
  for (uint32_t i = 0; i < info.bindingCount; ++i) {
    const auto &b = info.pBindings[i];

    uint64_t h = fnv1a_hash_64(b.binding);
    h = hash_combine(h, fnv1a_hash_64(b.descriptorCount));
    h = hash_combine(h, fnv1a_hash_64(static_cast<uint64_t>(b.descriptorType)));
    h = hash_combine(
        h, fnv1a_hash_64(static_cast<VkShaderStageFlags>(b.stageFlags)));

    if (b.pImmutableSamplers != nullptr) {
      for (uint32_t s = 0; s < b.descriptorCount; ++s) {
        const auto sampler_handle = reinterpret_cast<uintptr_t>(
            static_cast<VkSampler>(b.pImmutableSamplers[s]));
        h = hash_combine(h, fnv1a_hash_64(sampler_handle));
      }
    }

    if (binding_flags_info != nullptr && i < binding_flags_info->bindingCount) {
      h = hash_combine(
          h, fnv1a_hash_64(
                 static_cast<VkDescriptorBindingFlags>(
                     binding_flags_info->pBindingFlags[i])));
    }
    bindings_hash ^= h;
  }

  cache = hash_combine(cache, bindings_hash);
  return cache;
}

inline uint64_t hash_pipeline_layout(
    const vk::PipelineLayoutCreateInfo &createInfo) noexcept {
  uint64_t cache =
      fnv1a_hash_64(static_cast<VkPipelineLayoutCreateFlags>(createInfo.flags));
  cache = hash_combine(cache, fnv1a_hash_64(createInfo.pushConstantRangeCount));
  cache = hash_combine(cache, fnv1a_hash_64(createInfo.setLayoutCount));

  for (uint32_t i = 0; i < createInfo.pushConstantRangeCount; ++i) {
    auto &pcr = createInfo.pPushConstantRanges[i];
    cache = hash_combine(cache, fnv1a_hash_64(pcr.offset));
    cache = hash_combine(cache, fnv1a_hash_64(pcr.size));
    cache = hash_combine(
        cache,
        fnv1a_hash_64(static_cast<VkPipelineStageFlags>(pcr.stageFlags)));
  }

  for (uint32_t i = 0; i < createInfo.setLayoutCount; ++i) {
    auto &dsl = createInfo.pSetLayouts[i];
    auto raw_handle = static_cast<VkDescriptorSetLayout>(dsl);
    cache = hash_combine(
        cache, fnv1a_hash_64(reinterpret_cast<uintptr_t>(raw_handle)));
  }

  return cache;
}

} // namespace perEngine::cache

#endif // TESTENGINE_CACHE_HPP
