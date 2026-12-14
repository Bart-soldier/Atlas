#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Atlas/src/Platform/Vulkan/VulkanShader.h"
#include "Atlas/src/Platform/Vulkan/VulkanContext.h"
#include "Atlas/src/Platform/Vulkan/VulkanRendererAPI.h"
#include "Atlas/src/Platform/Vulkan/VulkanDescriptor.h"

#include "Atlas/src/Renderer/Renderer.h"

namespace Atlas
{
	VulkanGraphicsPipeline::VulkanGraphicsPipeline(const Shader& shader, const Descriptor& descriptor)
	{
        const VulkanContext&     context      = static_cast<const VulkanContext&>    (Renderer::GetGraphicsContext());
		const VulkanRendererAPI& rendererAPI  = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const VulkanShader&      vkShader     = static_cast<const VulkanShader&>     (shader);
		const VulkanDescriptor&  vkDescriptor = static_cast<const VulkanDescriptor&> (descriptor);
        
        const vk::raii::Device&       device                 = context.GetDevice();
        const uint32_t&               queueIndex             = context.GetQueueIndex();
        const vk::SurfaceFormatKHR&   swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const std::vector<vk::Image>& swapChainImages        = context.GetSwapChainImages();
		const vk::Format              depthFormat            = context.GetDepthFormat();

		auto bindingDescriptions   = vkShader.GetBindingDescriptions();
		auto attributeDescriptions = vkShader.GetAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo {
			.vertexBindingDescriptionCount   = static_cast<uint32_t>(bindingDescriptions  .size()),
			.pVertexBindingDescriptions      = bindingDescriptions.data(),
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
			.pVertexAttributeDescriptions    = attributeDescriptions.data()
		};

		vk::PipelineInputAssemblyStateCreateInfo inputAssembly {
			.topology = vk::PrimitiveTopology::eTriangleList
		};

		vk::PipelineViewportStateCreateInfo viewportState {
			.viewportCount = 1,
			.scissorCount  = 1
		};

		vk::PipelineRasterizationStateCreateInfo rasterizer {
			.depthClampEnable        = vk::False,
			.rasterizerDiscardEnable = vk::False,
			.polygonMode             = vk::PolygonMode::eFill,
			.cullMode                = vk::CullModeFlagBits::eBack,
			.frontFace               = vk::FrontFace::eCounterClockwise,
			.depthBiasEnable         = vk::False,
			.lineWidth               = 1.0f
		};

		vk::PipelineMultisampleStateCreateInfo multisampling {
			.rasterizationSamples = vk::SampleCountFlagBits::e1,
			.sampleShadingEnable  = vk::False
		};

		vk::PipelineDepthStencilStateCreateInfo depthStencil {
		    .depthTestEnable       = vk::True,
		    .depthWriteEnable      = vk::True,
		    .depthCompareOp        = vk::CompareOp::eLess,
		    .depthBoundsTestEnable = vk::False,
		    .stencilTestEnable     = vk::False
		};

		const std::array<vk::PipelineColorBlendAttachmentState, 2> colorBlendAttachments{ {
			{
				.blendEnable         = vk::True,
				.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
				.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
				.colorBlendOp        = vk::BlendOp::eAdd,
				.srcAlphaBlendFactor = vk::BlendFactor::eOne,
				.dstAlphaBlendFactor = vk::BlendFactor::eZero,
				.alphaBlendOp        = vk::BlendOp::eAdd,
				.colorWriteMask      = vk::ColorComponentFlagBits::eR |
									   vk::ColorComponentFlagBits::eG |
									   vk::ColorComponentFlagBits::eB |
									   vk::ColorComponentFlagBits::eA
			},
			{
				.blendEnable         = vk::False,
				.colorWriteMask      = vk::ColorComponentFlagBits::eR
			}
		} };

		vk::PipelineColorBlendStateCreateInfo colorBlending {
			.logicOpEnable   = vk::False,
			.logicOp         = vk::LogicOp::eCopy,
			.attachmentCount = static_cast<uint32_t>(colorBlendAttachments.size()),
			.pAttachments    = colorBlendAttachments.data()
		};

		const std::array<vk::DynamicState, 2> dynamicStates = {
			vk::DynamicState::eViewport,
			vk::DynamicState::eScissor
		};

		vk::PipelineDynamicStateCreateInfo dynamicState {
			.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
			.pDynamicStates    = dynamicStates.data()
		};

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo {
			.setLayoutCount         = 1,
			.pSetLayouts            = &*vkDescriptor.GetLayout(),
			.pushConstantRangeCount = 0
		};
		m_Layout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

		const std::array<vk::Format, 2> colorAttachmentFormats = {
			swapChainSurfaceFormat.format,
			vk::Format::eR32Sint
		};

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
			{
				.stageCount              = 2,
				.pStages                 = vkShader.GetShaderStages().data(),
				.pVertexInputState       = &vertexInputInfo,
				.pInputAssemblyState     = &inputAssembly,
				.pViewportState          = &viewportState,
				.pRasterizationState     = &rasterizer,
				.pMultisampleState       = &multisampling,
				.pDepthStencilState      = &depthStencil,
				.pColorBlendState        = &colorBlending,
				.pDynamicState           = &dynamicState,
				.layout                  = m_Layout,
				.renderPass              = nullptr
			},
			{
				.colorAttachmentCount    = static_cast<uint32_t>(colorAttachmentFormats.size()),
				.pColorAttachmentFormats = colorAttachmentFormats.data(),
				.depthAttachmentFormat   = depthFormat
			}
		};

		m_Pipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}

	VulkanGraphicsPipeline::~VulkanGraphicsPipeline()
	{
	}
}
