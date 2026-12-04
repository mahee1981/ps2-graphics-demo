#include <algorithm>

#include "VU0Math/mat4.hpp"
#include "logging/log.hpp"
#include "renderer/mesh.hpp"
#include "renderer/model.hpp"
#include "utils.hpp"

namespace Renderer
{

// temporary, need a model loading system
u32 Model::idCnt = 0;

Model::Model(const ps2math::Vec4 &position) : _transformComponent(position), id(idCnt++)
{
}

void Model::Update()
{
    ps2math::Mat4 rotationMatrix;
    // TODO: precompute the angle in radians anyway
    rotationMatrix = ps2math::Mat4::rotateX(rotationMatrix, Utils::ToRadians(_transformComponent.GetAngleX()));
    rotationMatrix = ps2math::Mat4::rotateY(rotationMatrix, Utils::ToRadians(_transformComponent.GetAngleY()));
    rotationMatrix = ps2math::Mat4::rotateZ(rotationMatrix, Utils::ToRadians(_transformComponent.GetAngleZ()));

    ps2math::Mat4 work;
    float scaleFactor = _transformComponent.GetScaleFactor();
    work = ps2math::Mat4::scale(work, ps2math::Vec4{scaleFactor, scaleFactor, scaleFactor, 1.0f});
    work = work * rotationMatrix;
    work = ps2math::Mat4::translate(work, _transformComponent.GetTranslate());

    _worldMatrix = work;

    _rotationMatrixInverse = rotationMatrix.Transpose();

}

// TODO: Move to a system maybe?
void Model::LoadModel(const char *fileName, const char *material_search_path)
{
    tinyobj::ObjReaderConfig reader_config;
    if (material_search_path != nullptr)
        reader_config.mtl_search_path = material_search_path; // Path to material files
    reader_config.triangulate = true;

    tinyobj::ObjReader reader;

    if (!reader.ParseFromFile(fileName, reader_config))
    {
        if (!reader.Error().empty())
        {
            LOG_ERROR("TinyObjReader: ") << reader.Error();
        }
    }

    if (!reader.Warning().empty())
    {
        LOG_WARNING("TinyObjReader: ") << reader.Warning();
    }

    auto &attrib = reader.GetAttrib();
    auto &shapes = reader.GetShapes();
    auto &materials = reader.GetMaterials();
    std::transform(
        materials.begin(),
        materials.end(),
        std::back_inserter(materialLUT),
        [](const tinyobj::material_t &tinyMaterial) {
            return Material(
                ps2math::Vec4{tinyMaterial.diffuse[0], tinyMaterial.diffuse[1], tinyMaterial.diffuse[2], 1.0f},
                tinyMaterial.diffuse_texname);
        });
    //
    LOG_INFO("Number of shapes: ") << shapes.size();
    // Loop over shapes and store the indices
    //
    meshList.reserve(shapes.size());
    for (size_t s = 0; s < shapes.size(); s++)
    {
        auto materialToVertCountMap = CountVerticesPerMaterial(shapes[s].mesh.material_ids);
        std::unordered_map<Model::MaterialIndex, std::size_t> MaterialMeshIdxMap;
        meshList.emplace_back(materialToVertCountMap);
        MaterialMesh &newMesh = meshList.back();

        LOG_INFO("Mesh ") << s << " size: " << shapes[s].mesh.indices.size();
        // Loop over faces(polygon)
        size_t index_offset = 0;
        for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++)
        {
            int materialIdx = shapes[s].mesh.material_ids[f];
            size_t fv = size_t(shapes[s].mesh.num_face_vertices[f]);
            size_t &materialMeshIdx = MaterialMeshIdxMap[materialIdx];

            // Loop over vertices in the face.
            for (size_t v = 0; v < fv; v++)
            {
                std::size_t currMatMeshIdx = materialMeshIdx + v;
                // access to vertex
                tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];
                tinyobj::real_t vx = attrib.vertices[3 * size_t(idx.vertex_index) + 0];
                tinyobj::real_t vy = attrib.vertices[3 * size_t(idx.vertex_index) + 1];
                tinyobj::real_t vz = attrib.vertices[3 * size_t(idx.vertex_index) + 2];
                newMesh[materialIdx].Vertices[currMatMeshIdx] = ps2math::Vec4{vx, vy, vz, 1.0f};

                // Check if `normal_index` is zero or positive. negative = no normal data
                if (idx.normal_index >= 0)
                {
                    tinyobj::real_t nx = attrib.normals[3 * size_t(idx.normal_index) + 0];
                    tinyobj::real_t ny = attrib.normals[3 * size_t(idx.normal_index) + 1];
                    tinyobj::real_t nz = attrib.normals[3 * size_t(idx.normal_index) + 2];
                    newMesh[materialIdx].Normals[currMatMeshIdx] = ps2math::Vec4{nx, ny, nz, 0.0f};
                }
                else
                {
                    LOG_WARNING("No normal found for vertex, adding default");
                    newMesh[materialIdx].Normals[currMatMeshIdx] = ps2math::Vec4{1.0f, 1.0f, 1.0f, 0.0f};
                }

                // Check if `texcoord_index` is zero or positive. negative = no texcoord data
                if (idx.texcoord_index >= 0)
                {
                    tinyobj::real_t tx = attrib.texcoords[2 * size_t(idx.texcoord_index) + 0];
                    tinyobj::real_t ty = attrib.texcoords[2 * size_t(idx.texcoord_index) + 1];
                    newMesh[materialIdx].Texels[currMatMeshIdx] = ps2math::Vec4{tx, ty, 1.0f, 0.0f};
                }
                else
                {
                    newMesh[materialIdx].Texels[currMatMeshIdx] = ps2math::Vec4{0.0f, 0.0f, 1.0f, 1.0f};
                }
            }
            index_offset += fv;
            materialMeshIdx += fv;
        }
    }
}

std::unordered_map<Model::MaterialIndex, Model::NumberOfVertices> Model::CountVerticesPerMaterial(
    const std::vector<int> &materialIds)
{
    std::unordered_map<Model::MaterialIndex, Model::NumberOfVertices> materialToNumVerticesMap;
    for (int materialId : materialIds)
        materialToNumVerticesMap[materialId] += 3;

    return materialToNumVerticesMap;
}

} // namespace Renderer
