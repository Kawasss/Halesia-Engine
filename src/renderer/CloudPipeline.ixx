export module Renderer.CloudPipeline;

import Renderer.RenderPipeline;

export class CloudPipeline : public RenderPipeline
{
public:
	void Start(const Payload& payload) override;
	void Execute(const Payload& payload, const std::vector<RenderableMesh>& objects) override;
	
	void ReloadShaders(const Payload& payload) override;

private:
};