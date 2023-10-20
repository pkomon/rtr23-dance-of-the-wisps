#include "shaders.h"

std::vector<char> vkUtil::readFile(std::string fileName) {

	std::ifstream file(fileName, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		std::stringstream message;
		message << "Failed to load \"" << fileName << "\"";
        throw std::runtime_error(message.str());
	}

	size_t filesize{ static_cast<size_t>(file.tellg()) };

	std::vector<char> buffer(filesize);
	file.seekg(0);
	file.read(buffer.data(), filesize);

	file.close();
	return buffer;
}

vk::ShaderModule vkUtil::createModule(std::string fileName, vk::Device device) {

	std::vector<char> sourceCode = readFile(fileName);

	vk::ShaderModuleCreateInfo moduleInfo = {};
	moduleInfo.flags = vk::ShaderModuleCreateFlags();
	moduleInfo.codeSize = sourceCode.size();
	moduleInfo.pCode = reinterpret_cast<const uint32_t*>(sourceCode.data());

	try {
		return device.createShaderModule(moduleInfo);
	}
	catch (vk::SystemError err) {
		std::stringstream message;
		message << "Failed to create shader module for \"" << fileName << "\"";
		throw std::runtime_error(message.str());
	}
}