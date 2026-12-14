module;

#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/material.h>

export module IO.Assimp;

import std;

export namespace assimp
{
	using size = unsigned int;

	struct SceneDeleter
	{
		void operator()(const aiScene* pData) const
		{
			::aiReleaseImport(pData);
		}
	};

	using Scene = std::unique_ptr<const aiScene, SceneDeleter>;

	Scene Import(const std::string_view& file, unsigned int flags)
	{
		return Scene(::aiImportFile(file.data(), flags));
	}
}