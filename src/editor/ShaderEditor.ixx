export module Editor.ShaderEditor;

import std;

import Core.Scene;

import System.Window;

import Editor.ShaderNodes;

template<typename T>
concept InheritsBasicNode = std::is_base_of_v<editor::BasicNode, T>;

export namespace editor
{
	class ShaderEditor : public Scene
	{
	public:
		void Start() override;
		void Update(float delta) override;
		void UpdateGUI(float delta) override;
		void MainThreadUpdate(float delta) override;

		void Destroy() override;

	private:
		static constexpr int INVALID_HOVERED = std::numeric_limits<int>::min();
		static constexpr float ACTIONS_WINDOW_REL_WIDTH = 0.2f;
		
		static float GetActionsWidth();
		static float GetEditorWidth();

		template<InheritsBasicNode T>
		void CreateNode()
		{
			std::shared_ptr<T> ptr = std::make_shared<T>();
			nodes.emplace(ptr->GetID(), std::move(ptr));
		}

		void DeleteNode(int id);
		void RemoveLinksTo(int id);

		Window* window;

		int hovered = INVALID_HOVERED;

		std::unordered_set<Link> links;
		std::unordered_map<int, std::shared_ptr<BasicNode>> nodes;
	};
}