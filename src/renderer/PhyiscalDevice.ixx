export module Renderer.PhyiscalDevice;

import std;

import Renderer.Surface;

import <vulkan/vulkan.h>;

export struct QueueFamilyIndices
{
	enum class TransferType
	{
		TransferOnly,
		TransferCompute,
		SecondQueue,
		SameQueue,
	};

	static std::string_view TransferTypeToString(TransferType type);

	std::optional<uint32_t> graphicsFamily;
	std::optional<uint32_t> presentFamily;
	std::optional<uint32_t> computeFamily;
	std::optional<uint32_t> transferFamily;

	TransferType transferType;

	bool HasValue()
	{
		return graphicsFamily.has_value() && presentFamily.has_value() && computeFamily.has_value() && transferFamily.has_value();
	}
};

export class PhysicalDevice
{
public:
	PhysicalDevice() = default;
	PhysicalDevice(VkPhysicalDevice physicalDevice);

	uint64_t VRAM()          const;
	uint64_t AdditionalRAM() const;

	QueueFamilyIndices QueueFamilies(Surface& surface) const;
	VkFormat GetDepthFormat() const;

	VkPhysicalDeviceProperties       Properties()       const;
	VkPhysicalDeviceMemoryProperties MemoryProperties() const;
	VkPhysicalDeviceFeatures         Features()         const;

	VkDevice GetLogicalDevice(Surface& surface);
	VkPhysicalDevice Device() const;

	bool IsValid() const { return physicalDevice != VK_NULL_HANDLE; }

private:
	std::pair<std::optional<std::uint32_t>, QueueFamilyIndices::TransferType> GetTransferIndex(const std::span<const VkQueueFamilyProperties>& properties) const;

	VkFormat GetSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
};