#include "Atlas/atlaspch.h"

#include "Atlas/Platform/Vulkan/VulkanPipeline.h"

#include "Atlas/Platform/Vulkan/VulkanShader.h"
#include "Atlas/Platform/Vulkan/VulkanBuffer.h"

namespace Atlas
{
	VulkanPipeline::VulkanPipeline(
		const vk::raii::Device& device,
		const vk::SurfaceFormatKHR& surfaceFormat,
		const vk::raii::DescriptorSetLayout& descriptorSetLayout,
		const std::filesystem::path& shaderPath)
	{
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

		auto bindingDescription = Vertex::GetBindingDescription();
		auto attributeDescriptions = Vertex::GetAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo {
			.vertexBindingDescriptionCount   = 1,
			.pVertexBindingDescriptions      = &bindingDescription,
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
			.setLayoutCount = 1,
			.pSetLayouts    = &*descriptorSetLayout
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
				.pColorAttachmentFormats = &surfaceFormat.format
			}
		};

		m_Pipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}
}
