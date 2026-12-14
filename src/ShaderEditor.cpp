module;

#include <imgui-1.91.7/imgui.h>
#include <imgui-1.91.7/misc/cpp/imgui_stdlib.h>
#include <imgui-1.91.7/imgui_internal.h>

#include <imnodes/imnodes.h>

module Editor.ShaderEditor;

import HalesiaEngine;

import Editor.ShaderNodes;

namespace editor
{
	void ShaderEditor::Start()
	{
		window = HalesiaEngine::GetInstance()->GetEngineCore().window;

		ImNodes::CreateContext(); // it is assumed that the shader editor is always created _after_ the main editor, meaning that the imgui context already exists

		CreateNode<ConstVec2Node>();
		CreateNode<ConstFloatNode>();
		CreateNode<FragmentOutputNode>();
	}

	void ShaderEditor::Update(float delta)
	{
		
	}
	
	void ShaderEditor::UpdateGUI(float delta)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_::ImGuiStyleVar_WindowRounding, 0);

		ImGui::BeginMainMenuBar();

		const float menuBarHeight = ImGui::GetWindowSize().y;

		if (ImGui::BeginMenu("file"))
		{
			if (ImGui::MenuItem("save"))
				;
			if (ImGui::MenuItem("load"))
				;
			ImGui::EndMenu();
		}

		if (ImGui::MenuItem("add node"))
		{
			
		}

		ImGui::EndMainMenuBar();

		ImGui::PushStyleVar(ImGuiStyleVar_::ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

		ImGui::SetNextWindowPos(ImVec2(GetActionsWidth(), menuBarHeight));
		ImGui::SetNextWindowSize(ImVec2(GetEditorWidth(), ImGui::GetMainViewport()->Size.y - menuBarHeight));

		ImGui::Begin("shader editor", nullptr, ImGuiWindowFlags_::ImGuiWindowFlags_NoDecoration);

		ImNodes::BeginNodeEditor();

		for (const auto& [id, node] : nodes)
		{
			node->Draw();
		}

		for (const Link& link : links)
			link.Draw();

		ImNodes::EndNodeEditor();

		int start, end;
		if (ImNodes::IsLinkCreated(&start, &end))
			links.emplace(start, end);

		int destroyed;
		if (ImNodes::IsLinkDestroyed(&destroyed))
		{
			auto it = std::find_if(links.begin(), links.end(), [&](const Link& l) { return l.Contains(destroyed); });
			if (it != links.end())
				links.erase(it);
		}

		int currHovered = INVALID_HOVERED;
		if (ImNodes::IsNodeHovered(&currHovered))
		{
			hovered = currHovered;
		}

		if (ImGui::BeginPopup("node actions"))
		{
			ImGui::Text("hovered ID: %i", hovered);

			if (ImGui::MenuItem("delete"))
				DeleteNode(hovered);

			ImGui::EndPopup();
		}

		ImGui::End();

		ImGui::PopStyleVar();

		ImGui::SetNextWindowPos(ImVec2(0, menuBarHeight));
		ImGui::SetNextWindowSize(ImVec2(GetActionsWidth(), ImGui::GetMainViewport()->Size.y - menuBarHeight));

		ImGui::Begin("hovered node", nullptr, ImGuiWindowFlags_::ImGuiWindowFlags_NoDecoration);

		if (hovered != INVALID_HOVERED)
		{
			if (ImGui::MenuItem("remove"))
				DeleteNode(hovered);
		}

		ImGui::End();

		ImGui::PopStyleVar();
	}

	void ShaderEditor::DeleteNode(int id)
	{
		if (hovered == id)
			hovered = INVALID_HOVERED;

		nodes.erase(id);
		RemoveLinksTo(id);
	}

	void ShaderEditor::RemoveLinksTo(int id)
	{
		for (auto it = links.begin(); it != links.end();)
		{
			if (it->Contains(id))
				it = links.erase(it);
			else
				it++;
		}
	}

	float ShaderEditor::GetActionsWidth()
	{
		return 120;//ACTIONS_WINDOW_REL_WIDTH * ImGui::GetMainViewport()->Size.x;
	}

	float ShaderEditor::GetEditorWidth()
	{
		return  ImGui::GetMainViewport()->Size.x - 120; // *(1.0f - ACTIONS_WINDOW_REL_WIDTH);
	}

	void ShaderEditor::MainThreadUpdate(float delta)
	{

	}

	void ShaderEditor::Destroy()
	{
		ImNodes::DestroyContext();
	}
}