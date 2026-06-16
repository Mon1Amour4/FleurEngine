#include "Model.h"

#include <span>

#include "FleurAllocator.hpp"

//======================================================================
// Model
Fleur::Graphics::Model::Model(std::string_view modelName)
    : m_Name(modelName)
    , m_MeshCount(0)
    , m_ModelVertexCount(0)
    , m_ModelIndicesCount(0)
    , m_PrimitiveCount(0)
{
}

Fleur::Graphics::Model::Model(Model&& other) noexcept
    : m_Name(std::move(other.m_Name))
    , m_MeshCount(other.m_MeshCount)
    , m_ModelVertexCount(other.m_ModelVertexCount)
    , m_Meshes(std::move(other.m_Meshes))
    , m_ModelIndicesCount(other.m_ModelIndicesCount)
    , m_Vertices(std::move(other.m_Vertices))
    , m_Indices(std::move(other.m_Indices))
    , m_Materials(std::move(other.m_Materials))
    , m_PrimitiveCount(other.m_PrimitiveCount)
{
    other.m_MeshCount = 0;
    other.m_ModelVertexCount = 0;
    other.m_ModelIndicesCount = 0;
    other.m_PrimitiveCount = 0;
}

Fleur::Graphics::Model& Fleur::Graphics::Model::operator=(Model&& other) noexcept
{
    if (this != &other)
    {
        m_Name = std::move(other.m_Name);
        m_MeshCount = other.m_MeshCount;
        m_ModelVertexCount = other.m_ModelVertexCount;
        m_Meshes = std::move(other.m_Meshes);
        m_ModelIndicesCount = other.m_ModelIndicesCount;
        m_PrimitiveCount = other.m_PrimitiveCount;

        other.m_MeshCount = 0;
        other.m_ModelVertexCount = 0;
        other.m_ModelIndicesCount = 0;
        other.m_PrimitiveCount = 0;
    }
    return *this;
}

//======================================================================
// Model::Mesh

Fleur::Graphics::Model::Mesh::Mesh(Mesh&& other) noexcept
    : m_Primitives(std::move(other.m_Primitives))
    , m_MeshName(std::move(other.m_MeshName))
    , m_MeshVertexStart(other.m_MeshVertexStart)
    , m_MeshVertexEnd(other.m_MeshVertexEnd)
    , m_MeshIndexStart(other.m_MeshIndexStart)
    , m_MeshIndexEnd(other.m_MeshIndexEnd)
    , m_MeshVertexCount(other.m_MeshVertexCount)
    , m_MeshIndicesCount(other.m_MeshIndicesCount)
{
    m_Primitives.shrink_to_fit();

    m_MeshVertexStart = 0;
    m_MeshVertexEnd = 0;
    m_MeshIndexStart = 0;
    m_MeshIndexEnd = 0;
    m_MeshVertexCount = 0;
    m_MeshIndicesCount = 0;
}

const Fleur::Graphics::FLMaterial* Fleur::Graphics::Model::GetMaterial(uint32_t idx) const
{
    if (idx >= m_Materials.size())
        return nullptr;

    return &m_Materials[idx];
}

Fleur::Graphics::MeshBuilder Fleur::Graphics::Model::CreateSubmesh(std::string_view meshName)
{
    return Fleur::Graphics::MeshBuilder(meshName, this);
}

Fleur::Graphics::Model* Fleur::Graphics::Model::QuadModel(Fleur::Graphics::FLMaterial&& material)
{
    Fleur::Memory::FleurAllocator<Fleur::Graphics::Model> allocator;
    Fleur::Graphics::Model* quadModel = allocator.construct_at("QuadModel");
    quadModel->m_Materials.emplace_back(std::move(material));
    Fleur::Graphics::MeshBuilder builder = quadModel->CreateSubmesh("QuadMesh");
    builder.AddPrimitive(Model::Mesh::Primitive::PrimitiveShape::Quad).Commit();
    return quadModel;
}

void Fleur::Graphics::Model::PostCreate(SFLPostCreateInfo& info)
{
    m_Vertices = std::move(info.m_Vertices);
    m_Indices = std::move(info.m_Indices);
    m_Materials = std::move(info.materials);
    m_WorldTransforms = std::move(info.worldTransforms);
    m_MeshInstanceBatches = std::move(info.instanceBatches);

    m_Meshes = std::move(info.meshes);
    m_MeshCount = m_Meshes.size();

    m_ModelVertexCount = info.modelVertexCount;
    m_ModelIndicesCount = info.modelIndicesCount;

    m_PrimitiveCount = info.primitiveCount;
}

//======================================================================
// MeshBuilder
Fleur::Graphics::MeshBuilder::MeshBuilder(std::string_view meshName, Model* model)
    : m_Name(meshName)
    , m_Model(model)
    , m_Mesh(&m_Model->m_Meshes.emplace_back())
{
    m_Mesh->m_MeshIndexStart = m_Model->m_Indices.size();
    m_Mesh->m_MeshVertexStart = m_Model->m_Vertices.size();
    m_Model->m_MeshCount += 1;
}

Fleur::Graphics::MeshBuilder& Fleur::Graphics::MeshBuilder::AddPrimitive(Model::Mesh::Primitive::PrimitiveShape shape)
{
    if (shape == Model::Mesh::Primitive::PrimitiveShape::Quad)
    {
        Model::Mesh::Primitive& primitive = m_Mesh->m_Primitives.emplace_back();

        std::vector<Fleur::Graphics::SVertexData, Fleur::Memory::FleurAllocator<Fleur::Graphics::SVertexData>> vertices{
            {glm::vec3(-0.5f, 0.5f, 0)}, {glm::vec3(-0.5f, -0.5f, 0)}, {glm::vec3(0.5f, 0.5f, 0)}, {glm::vec3(0.5f, -0.5f, 0)}};

        primitive.m_VertexStart = m_Model->m_Vertices.size();
        m_Model->m_Vertices.reserve(m_Model->m_Vertices.size() + vertices.size());
        m_Model->m_Vertices.insert(m_Model->m_Vertices.end(), vertices.begin(), vertices.end());
        primitive.m_VertexCount = vertices.size();
        primitive.m_VertexEnd = m_Model->m_Vertices.size();
        m_Mesh->m_MeshVertexCount += vertices.size();
        m_Mesh->m_MeshVertexEnd = m_Mesh->m_MeshVertexStart + m_Mesh->m_MeshVertexCount;

        std::vector<uint32_t, Fleur::Memory::FleurAllocator<uint32_t>> indices{0, 1, 2, 2, 1, 3, 0, 2, 3};

        primitive.m_IdxStart = m_Model->m_Indices.size();
        m_Model->m_Indices.reserve(m_Model->m_Indices.size() + indices.size());
        m_Model->m_Indices.insert(m_Model->m_Indices.end(), indices.begin(), indices.end());
        primitive.m_IdxCount = indices.size();
        primitive.m_IdxEnd = m_Model->m_Indices.size();
        m_Mesh->m_MeshIndicesCount += indices.size();
        m_Mesh->m_MeshIndexEnd = m_Mesh->m_MeshIndexStart + m_Mesh->m_MeshIndicesCount;

        primitive.m_MatIdx = 0;
    }
    return *this;
}

void Fleur::Graphics::MeshBuilder::Commit()
{
    Fleur::Memory::FleurAllocator<Fleur::Graphics::MeshBuilder> allocator;
    allocator.deallocate(this, 1);
}
