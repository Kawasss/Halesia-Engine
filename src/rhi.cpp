module Renderer.RHI;

import Renderer.CommandBuffer;
import Renderer.FramesInFlight;
import Renderer.VulkanGarbageManager;
import Renderer.Buffer;
import Renderer.Vulkan;
import Renderer.VulkanAPIError;

import <vulkan/vulkan.h>;

import std;

#undef CreateSemaphore

namespace rhi
{
	struct Core
	{
		std::array<CommandBuffer, FIF::FRAME_COUNT> buffers;

		std::array<VkFence, FIF::FRAME_COUNT> fences;
		std::array<VkSemaphore, FIF::FRAME_COUNT> imgSemaphores;
		std::vector<VkSemaphore> swapchainSemaphores;

		VkCommandPool commandPool;
		VkQueue queue;
		VkQueue presentQueue;

		const Swapchain* swapchain;

		std::uint32_t prevIndex;
		std::uint32_t imageIndex;
		std::size_t frameCount;
	};

	std::unique_ptr<Core> rcore;

	VkFence& GetCurrFence()
	{
		return rcore->fences[FIF::frameIndex];
	}

	VkSemaphore& GetCurrImgSemaphore()
	{
		return rcore->imgSemaphores[FIF::frameIndex];
	}

	VkSemaphore& GetCurrSwapchainSemaphore()
	{
		return rcore->swapchainSemaphores[rcore->imageIndex];
	}

	VkFramebuffer GetCurrentSwapchainFramebuffer()
	{
		return rcore->swapchain == nullptr ? VK_NULL_HANDLE : rcore->swapchain->framebuffers[rcore->imageIndex];
	}

	void UnbindSwapchain()
	{
		rcore->swapchain = nullptr;

		for (const auto& sem : rcore->swapchainSemaphores)
			vkDestroySemaphore(Vulkan::GetContext().logicalDevice, sem, nullptr);

		rcore->swapchainSemaphores.clear();
	}

	void BindToSwapchain(const Swapchain* swapchain)
	{
		UnbindSwapchain();

		rcore->swapchain = swapchain;
		rcore->swapchainSemaphores.resize(swapchain->images.size());

		for (auto& sem : rcore->swapchainSemaphores)
			sem = Vulkan::CreateSemaphore();
	}

	void InitSync()
	{
		for (std::size_t i = 0; i < FIF::FRAME_COUNT; i++)
		{
			rcore->imgSemaphores[i] = Vulkan::CreateSemaphore();
			rcore->fences[i] = Vulkan::CreateFence(VK_FENCE_CREATE_SIGNALED_BIT);
		}
	}

	void DestroySync()
	{
		for (const VkSemaphore& sem : rcore->imgSemaphores)
			::vkDestroySemaphore(Vulkan::GetContext().logicalDevice, sem, nullptr);

		for (const VkFence& fen : rcore->fences)
			::vkDestroyFence(Vulkan::GetContext().logicalDevice, fen, nullptr);

		UnbindSwapchain();
	}

	void Init()
	{
		rcore = std::make_unique<Core>();
		
		rcore->swapchain = nullptr;
		rcore->prevIndex = FIF::FRAME_COUNT - 1;
		rcore->imageIndex = 0;
		rcore->frameCount = 0;

		rcore->commandPool = Vulkan::FetchNewCommandPool(Vulkan::GetContext().graphicsIndex);
		rcore->queue = Vulkan::GetContext().graphicsQueue;
		rcore->presentQueue = Vulkan::GetContext().presentQueue;

		VkCommandBufferAllocateInfo allocInfo {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = rcore->commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = static_cast<std::uint32_t>(rcore->buffers.size())
		};

		Vulkan::AllocateCommandBuffers(allocInfo, rcore->buffers);

		for (std::size_t i = 0; i < rcore->buffers.size(); i++)
			Vulkan::SetDebugName(rcore->buffers[i].Get(), std::format("rhi cmd buffer {}", i).c_str());

		InitSync();
	}

	bool PresentToSwapchain()
	{
		bool ret = false;

		if (rcore->swapchain == nullptr)
			return ret;

		VkPresentInfoKHR presentInfo{};
		presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		presentInfo.waitSemaphoreCount = 1;
		presentInfo.pWaitSemaphores = &GetCurrSwapchainSemaphore();

		presentInfo.swapchainCount = 1;
		presentInfo.pSwapchains = &rcore->swapchain->vkSwapchain;
		presentInfo.pImageIndices = &rcore->imageIndex;

		VkResult result = vkQueuePresentKHR(rcore->presentQueue, &presentInfo);
		if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
		{
			ret = true;
		}
		else CheckVulkanResult("Failed to present the swap chain image", result);

		win32::CriticalSection& section = Vulkan::GetQueueCriticalSection(rcore->queue);
		section.Unlock();

		rcore->frameCount++;
		return ret;
	}

	bool GetNextSwapchainImage() // true if resize
	{
		if (rcore->swapchain == nullptr)
			return false;

		bool ret = false;

		VkResult result = ::vkAcquireNextImageKHR(Vulkan::GetContext().logicalDevice, rcore->swapchain->vkSwapchain,
			std::numeric_limits<std::uint64_t>::max(), GetCurrImgSemaphore(), VK_NULL_HANDLE, &rcore->imageIndex);

		if (result == VK_ERROR_OUT_OF_DATE_KHR)
		{
			ret = true;
		}
		else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
			throw VulkanAPIError("Failed to acquire the next swap chain image", result);
		return ret;
	}

	void SubmitBuffer()
	{
		if (rcore->swapchain == nullptr)
			return;

		VkPipelineStageFlags waitStages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

		VkSubmitInfo submitInfo
		{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &GetCurrImgSemaphore(),
			.pWaitDstStageMask = &waitStages,
			.commandBufferCount = 1,
			.pCommandBuffers = &GetActiveCommandBuffer().Get(),
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &GetCurrSwapchainSemaphore(),
		};

		win32::CriticalSection& section = Vulkan::GetQueueCriticalSection(rcore->queue);
		section.Lock();

		VkResult result = vkQueueSubmit(rcore->queue, 1, &submitInfo, GetCurrFence());
		CheckVulkanResult("Failed to submit the queue", result);
	}

	bool SwapBuffers()
	{
		GetActiveCommandBuffer().End();

		SubmitBuffer();
		bool ret = PresentToSwapchain();

		//ret = ret || GetNextSwapchainImage();
		
		rcore->prevIndex = FIF::frameIndex;
		FIF::frameIndex = (FIF::frameIndex + 1) % FIF::FRAME_COUNT;

		return ret;
	}

	void Destroy()
	{
		Vulkan::YieldCommandPool(Vulkan::GetContext().graphicsIndex, rcore->commandPool);
		DestroySync();
	}

	void WaitForFences()
	{
		VkResult result = vkWaitForFences(Vulkan::GetContext().logicalDevice, 1, &GetCurrFence(), true, std::numeric_limits<std::uint64_t>::max());
		CheckVulkanResult("Failed to wait for fences", result);
		result = vkResetFences(Vulkan::GetContext().logicalDevice, 1, &GetCurrFence());
		CheckVulkanResult("Failed to reset fences", result);
	}

	void RestartBuffer()
	{
		WaitForFences();
		GetNextSwapchainImage();

		GetActiveCommandBuffer().Reset();
		GetActiveCommandBuffer().Begin();
	}

	void CopyBuffer(const Buffer& src, const Buffer& dst, const std::span<const VkBufferCopy>& regions)
	{
		GetActiveCommandBuffer().CopyBuffer(src.Get(), dst.Get(), static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyBuffer(const Buffer& src, const Buffer& dst, const VkBufferCopy& region)
	{
		GetActiveCommandBuffer().CopyBuffer(src.Get(), dst.Get(), 1, &region);
	}

	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkImageCopy>& regions)
	{
		GetActiveCommandBuffer().CopyImage(src.image.Get(), srcImageLayout, dst.image.Get(), dstImageLayout, static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const VkImageCopy& region)
	{
		GetActiveCommandBuffer().CopyImage(src.image.Get(), srcImageLayout, dst.image.Get(), dstImageLayout, 1, &region);
	}

	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkBufferImageCopy>& regions)
	{
		GetActiveCommandBuffer().CopyBufferToImage(src.Get(), dst.image.Get(), dstImageLayout, static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const VkBufferImageCopy& region)
	{
		GetActiveCommandBuffer().CopyBufferToImage(src.Get(), dst.image.Get(), dstImageLayout, 1, &region);
	}

	void FillBuffer(const Buffer& dst, VkDeviceSize offset, VkDeviceSize size, std::uint32_t data)
	{
		GetActiveCommandBuffer().FillBuffer(dst.Get(), offset, size, data);
	}

	const CommandBuffer& GetActiveCommandBuffer()
	{
		return rcore->buffers[FIF::frameIndex];
	}
}