#pragma once

struct aiScene;
struct aiMesh;
struct aiMaterial;
struct cgltf_data;
struct cgltf_mesh;
struct cgltf_material;
struct cgltf_primitive;

namespace Fleur::Graphics
{
struct VertexData;
class Material;

class FLEUR_API Model
{
    friend class CGLTFModelFabric;
    friend class MeshBuilder;

public:
    class FLEUR_API Primitive
    {
    public:
        enum PrimitiveShape
        {
            Quad,
            Sphere,
            Trinagle
        };
        Primitive(const cgltf_primitive* primitive, uint32_t material, std::vector<Fleur::Graphics::VertexData>& vertices, std::vector<uint32_t>& indices);
        Primitive(uint32_t vertexStart, uint32_t vertexCount, uint32_t indexStart, uint32_t indexCount, uint32_t materialIdx);
        ~Primitive() = default;

        inline uint32_t VertexCount() const
        {
            return m_PrimitiveVertexCount;
        }
        inline uint32_t IndexCount() const
        {
            return m_PrimitiveIndicesCount;
        }

        inline uint32_t VertexStart() const
        {
            return m_PrimitiveVertexStart;
        }
        inline uint32_t VertexEnd() const
        {
            return m_PrimitiveVertexEnd;
        }

        inline uint32_t IndexStart() const
        {
            return m_PrimitiveIndexStart;
        }
        inline uint32_t IndexEnd() const
        {
            return m_PrimitiveIndexEnd;
        }

        [[nodiscard]] inline uint32_t VertexSize() const
        {
            return m_PrimitiveVertexCount * sizeof(float);
        }
        [[nodiscard]] inline uint32_t IndexSize() const
        {
            return m_PrimitiveIndicesCount * sizeof(uint32_t);
        }

        [[nodiscard]] inline uint32_t MaterialIdx() const
        {
            return m_MatIdx;
        }

    private:
        uint32_t m_MatIdx;

        uint32_t m_PrimitiveVertexStart;
        uint32_t m_PrimitiveVertexEnd;

        uint32_t m_PrimitiveIndexStart;
        uint32_t m_PrimitiveIndexEnd;

        uint32_t m_PrimitiveVertexCount;
        uint32_t m_PrimitiveIndicesCount;
    };

    class FLEUR_API Mesh
    {
    public:
        Mesh(std::string_view name, uint32_t vertexStart, uint32_t indexStart);
        Mesh(cgltf_mesh* mesh, const cgltf_material* baseMaterials, std::vector<Fleur::Graphics::VertexData>& vertices, std::vector<uint32_t>& indices);
        Mesh(std::string_view name);
        ~Mesh() = default;

        inline std::string_view Name() const
        {
            return m_MeshName;
        }

        inline const Primitive* Primitives() const
        {
            if (m_Primitives.size() == 0)
                return nullptr;
            return &m_Primitives[0];
        }
        inline uint32_t PrimitivesCount() const
        {
            return static_cast<uint32_t>(m_Primitives.size());
        }

        void AddPrimitive(uint32_t vertexStart, uint32_t vertexCount, uint32_t indexStart, uint32_t indexCount, uint32_t materialIdx);

    private:
        std::vector<Primitive> m_Primitives;

        std::string m_MeshName;

        uint32_t m_MeshVertexStart;
        uint32_t m_MeshVertexEnd;
        uint32_t m_MeshIndexStart;
        uint32_t m_MeshIndexEnd;
        uint32_t m_MeshVertexCount;
        uint32_t m_MeshIndicesCount;
    };

    class FLEUR_API MeshBuilder
    {
    public:
        MeshBuilder(std::string_view name, Model* model);
        MeshBuilder& AddPrimitive(Primitive::PrimitiveShape shape);
        void Commit();

    private:
        std::string_view m_Name;
        Model* m_Model;
        uint32_t m_VertexStart;
        uint32_t m_VertexCount;
        uint32_t m_IndexStart;
        uint32_t m_IndexCount;
        Model::Mesh m_Mesh;
    };

    Model(std::string_view modelName);
    ~Model() = default;

    Model(Model&& other) noexcept;
    Model& operator=(Model&& other) noexcept;

    inline std::string_view GetName() const
    {
        return m_Name;
    }
    inline uint32_t GetMeshCount() const
    {
        return m_MeshCount;
    }
    inline uint32_t GetVertexCount() const
    {
        return m_ModelVertexCount;
    }
    inline uint32_t GetIndicesCount() const
    {
        return m_ModelIndicesCount;
    }
    [[nodiscard]] inline const VertexData* GetVerticesData() const
    {
        return m_Vertices.data();
    }
    [[nodiscard]] inline const uint32_t* GetIndicesData() const
    {
        return m_Indices.data();
    }
    [[nodiscard]] const std::vector<Fleur::Graphics::Model::Mesh>* GetMeshesPtr() const
    {
        return &m_Meshes;
    }

    void PostLoad(cgltf_data* data);

    const Material* GetMaterial(uint32_t idx) const;

    Mesh* AddMesh(std::string_view name);
    static Model* QuadModel();

    MeshBuilder CreateSubmesh(std::string_view name);

private:
    std::string m_Name;
    uint32_t m_MeshCount;
    uint32_t m_ModelVertexCount;
    uint32_t m_ModelIndicesCount;
    std::vector<Fleur::Graphics::VertexData> m_Vertices;
    std::vector<uint32_t> m_Indices;
    std::vector<Model::Mesh> m_Meshes;

    std::vector<Material> m_Materials;
};

class ModelFabricBase
{
public:
    ModelFabricBase() = default;
    virtual ~ModelFabricBase() = default;

    virtual Model* ProcessModel(bool async = true) = 0;
};

class CGLTFModelFabric : public ModelFabricBase
{
public:
    CGLTFModelFabric(std::string_view name, const cgltf_data const* data);
    virtual ~CGLTFModelFabric() override = default;

    virtual Model* ProcessModel(bool async = true) override;

private:
    const cgltf_data* const m_Data;
    std::string_view m_Name;
};
}  // namespace Fleur::Graphics
