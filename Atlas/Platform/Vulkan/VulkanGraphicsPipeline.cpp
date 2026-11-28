#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanGraphicsPipeline.h"
#include "Atlas/Platform/Vulkan/VulkanShader.h"
#include "Atlas/Platform/Vulkan/VulkanContext.h"
#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

#include "Atlas/Renderer/Renderer.h"

namespace Atlas
{
	// TODO: REMOVE
	struct QuadVertex
	{
		glm::vec3 Position;
		glm::vec4 Color;
		glm::vec2 TexCoord;
		uint32_t  TexIndex;
		float     TilingFactor;

		// Editor-only
		int EntityID;

		static vk::VertexInputBindingDescription GetBindingDescription()
		{
			return
			{
				.binding = 0,
				.stride = sizeof(QuadVertex),
				.inputRate = vk::VertexInputRate::eVertex
			};
		}

		static std::array<vk::VertexInputAttributeDescription, 6> GetAttributeDescriptions()
		{
			return
			{
				{
					{
						.location = 0,
						.binding = 0,
						.format = vk::Format::eR32G32B32Sfloat,
						.offset = offsetof(QuadVertex, Position)
					 },
					 {
						 .location = 1,
						 .binding = 0,
						 .format = vk::Format::eR32G32B32A32Sfloat,
						 .offset = offsetof(QuadVertex, Color)
					 },
					 {
						.location = 2,
						.binding = 0,
						.format = vk::Format::eR32G32Sfloat,
						.offset = offsetof(QuadVertex, TexCoord)
					 },
					 {
						.location = 3,
						.binding = 0,
						.format = vk::Format::eR32Uint,
						.offset = offsetof(QuadVertex, TexIndex)
					 },
					 {
						.location = 4,
						.binding = 0,
						.format = vk::Format::eR32Sfloat,
						.offset = offsetof(QuadVertex, TilingFactor)
					 },
					 {
						.location = 5,
						.binding = 0,
						.format = vk::Format::eR32Sint,
						.offset = offsetof(QuadVertex, EntityID)
					 },
				}
			};
		}
	};

	VulkanGraphicsPipeline::VulkanGraphicsPipeline(const Shader& shader)
	{
        const VulkanContext&     context     = static_cast<const VulkanContext&>    (Renderer::GetGraphicsContext());
		const VulkanRendererAPI& rendererAPI = static_cast<const VulkanRendererAPI&>(Renderer::GetRendererAPI());
		const VulkanShader&      vkShader    = static_cast<const VulkanShader&>     (shader);
        
        const vk::raii::Device&       device                 = context.GetDevice();
        const uint32_t&               queueIndex             = context.GetQueueIndex();
        const vk::SurfaceFormatKHR&   swapChainSurfaceFormat = context.GetSwapChainSurfaceFormat();
        const std::vector<vk::Image>& swapChainImages        = context.GetSwapChainImages();

		const vk::raii::DescriptorSetLayout& descriptorSetLayout = rendererAPI.GetDescriptorSetLayout();

		// TODO BINDING REFACTOR
		auto bindingDescription    = QuadVertex::GetBindingDescription();
		auto attributeDescriptions = QuadVertex::GetAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo {
			.vertexBindingDescriptionCount   = 1,
			.pVertexBindingDescriptions      = &bindingDescription,
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
			.pVertexAttributeDescriptions    = attributeDescriptions.data()
		};
		// END TODO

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

		vk::PipelineColorBlendAttachmentState colorBlendAttachment {
			.blendEnable    = vk::False,
			.colorWriteMask = vk::ColorComponentFlagBits::eR |
							  vk::ColorComponentFlagBits::eG |
							  vk::ColorComponentFlagBits::eB |
							  vk::ColorComponentFlagBits::eA
		};

		vk::PipelineColorBlendStateCreateInfo colorBlending {
			.logicOpEnable   = vk::False,
			.logicOp         = vk::LogicOp::eCopy,
			.attachmentCount = 1,
			.pAttachments    = &colorBlendAttachment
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
			.pSetLayouts            = &*descriptorSetLayout,
			.pushConstantRangeCount = 0
		};
		m_Layout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
			{
				.stageCount              = 2,
				.pStages                 = vkShader.GetShaderStages().data(),
				.pVertexInputState       = &vertexInputInfo,
				.pInputAssemblyState     = &inputAssembly,
				.pViewportState          = &viewportState,
				.pRasterizationState     = &rasterizer,
				.pMultisampleState       = &multisampling,
				.pColorBlendState        = &colorBlending,
				.pDynamicState           = &dynamicState,
				.layout                  = m_Layout,
				.renderPass              = nullptr
			},
			{
				.colorAttachmentCount    = 1,
				.pColorAttachmentFormats = &swapChainSurfaceFormat.format
			}
		};

		m_Pipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}

	VulkanGraphicsPipeline::~VulkanGraphicsPipeline()
	{
	}
}
