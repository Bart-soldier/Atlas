#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanPipeline.h"
#include "Atlas/Platform/Vulkan/VulkanShader.h"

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

	VulkanPipeline::VulkanPipeline(
		const vk::raii::Device&              device,
		const vk::SurfaceFormatKHR&          swapChainSurfaceFormat,
		const vk::raii::DescriptorSetLayout& descriptorSetLayout,
		const std::filesystem::path&         shaderPath
	)
	{
		// TODO SHADER REFACTOR
		VulkanShader shader(device, shaderPath);

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo {
			.stage  = vk::ShaderStageFlagBits::eVertex,
			.module = shader.GetModule(),
			.pName  = "vertMain"
		};
		vk::PipelineShaderStageCreateInfo fragShaderStageInfo {
			.stage  = vk::ShaderStageFlagBits::eFragment,
			.module = shader.GetModule(),
			.pName  = "fragMain"
		};
		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };
		// END TODO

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
				.pStages                 = shaderStages,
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
}
