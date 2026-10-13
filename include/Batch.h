#pragma once

#include <glm/fwd.hpp>

#include "Vertex.h"
#include "View.h"
#include "VertexArray.h"
#include "GLTypeDefs.h"
#include "BatchConfig.h"
#include "VertexArrayObject.h"

#include <typeindex>
#include <unordered_map>
#include <vector>
#include <memory>
#include <list>
#include <array>
#include <memory>
#include <functional>

constexpr static std::size_t BATCH_VERTEX_CAPACITY = 65000; //! maximum number of vertices per batch

class Shader;
struct RenderContext
{
    View view;
    const glm::mat4 *view_mat;
    Shader *p_shader = nullptr;
    ShaderProgram *p_shader_program = nullptr;
    TextureArray tex_ids;
};

class BatchI
{

public:
    BatchI(VAOId layout);
    virtual ~BatchI();

    virtual void flush(View &view, Shader &shader, TextureArray textures) = 0;
    virtual void flush(std::size_t begin, std::size_t end, RenderContext context) = 0;
    virtual void flush(std::size_t begin, RenderContext context) = 0;
    GLuint initVertexArrayObject(VAOId layout);

    void addVertices(const void *vertex_data, std::size_t data_size);
    void addInstance(const void *instance_data, std::size_t data_size);

    float getDepth(std::size_t index) const
    {
        assert(m_buffer_with_depth != nullptr);
        return *reinterpret_cast<const float *>(m_buffer_with_depth +
                                                index * m_instance_size +
                                                m_depth_offset);
    }

    virtual void sortByDepth() = 0;
    //! finds first instance index higher than given depth
    std::size_t firstHigherThan(std::size_t begin, float query_depth) const
    {
        assert(m_buffer_with_depth != nullptr);
        for (std::size_t instance_id = begin; instance_id < m_instance_count; ++instance_id)
        {
            float depth = *reinterpret_cast<const float *>((m_buffer_with_depth +
                                                            instance_id * m_instance_size +
                                                            m_depth_offset));
            if (depth > query_depth)
            {
                return instance_id;
            }
        }
        return m_instance_count;
    }

private:
    // virtual GLuint initVertexArrayObjectImpl(VAOId layout) {};

public:
    std::size_t m_depth_offset;  //!< depth is offset this many bytes from start of the instance
    std::size_t m_instance_size; //!< size of one instance in bytes

    std::size_t m_instance_count = 0;
    std::size_t m_vertex_count = 0;

protected:
    GLuint m_instance_buffer;
    GLuint m_vertex_buffer;
    GLuint m_vao;

protected:
    alignas(16) std::vector<std::byte> m_vertex_data;
    alignas(16) std::vector<std::byte> m_instance_data;
    std::byte *m_buffer_with_depth = nullptr;

    VAOId m_layout;
};

class VertexBatch : public BatchI
{
public:
    VertexBatch(VAOId layout);

    void flush(View &view, Shader &shader, TextureArray textures) override;
    void flush(std::size_t begin, std::size_t end, RenderContext context) override;
    void flush(std::size_t begin, RenderContext context) override;

    void sortByDepth() override;
};

class InstancedBatch : public BatchI
{
public:
    InstancedBatch(std::vector<std::byte> vertex_data, VAOId layout);

    void flush(View &view, Shader &shader, TextureArray textures) final;
    void flush(std::size_t begin, std::size_t end, RenderContext context) final;
    void flush(std::size_t begin, RenderContext context) final;
    void sortByDepth() override
    {
        m_buffer_with_depth = nullptr;
    }
};

template <class InstanceT>
class DepthBatch : public InstancedBatch
{
public:
    DepthBatch(std::vector<std::byte> vertex_data, VAOId layout)
        : InstancedBatch(vertex_data, layout) {}

    void sortByDepth() override
    {
        m_buffer_with_depth = m_instance_data.data();
        InstanceT *p_instance_data = reinterpret_cast<InstanceT *>(m_instance_data.data());

        std::sort(p_instance_data,
                  p_instance_data + m_instance_count,
                  [](InstanceT &i1, InstanceT &i2)
                  { return i1.depth < i2.depth; });
    }

private:
};

VAOId makeSpriteVAO();
VAOId makeTextVAO();

std::unique_ptr<BatchI> makeSpriteBatch();
std::unique_ptr<BatchI> makeTextBatch();
std::unique_ptr<BatchI> makeVertexBatch();

class Renderer;
class BatchRegistry
{
    friend Renderer;

public:
    using BatchMaker = std::function<std::unique_ptr<BatchI>()>;

private:
    using BatchHolderFlat = std::vector<std::pair<BatchConfig, std::unique_ptr<BatchI>>>;
    using BatchConfigs = std::vector<BatchConfig>;

public:
    void renderAll(const glm::mat4& view_mat);

    template <class DrawableT>
    void pushDrawable(const DrawableT &instance, const BatchConfig &config)
    {
        std::size_t batch_type_id = m_drawable_type_batch_id.at(DrawableT::ID);
        BatchHolderFlat &batch_holder = m_batches.at(batch_type_id);
        BatchConfigs &configs = m_batch_configs.at(batch_type_id);

        std::size_t batch_holder_id = std::find(begin(configs), end(configs), config) - begin(configs);
        if (batch_holder_id == batch_holder.size()) [[unlikely]]
        {
            batch_holder.emplace_back(config, m_batch_makers.at(batch_type_id)());
            configs.push_back(config);
        }

        batch_holder.at(batch_holder_id).second->addInstance(&instance, sizeof(DrawableT));
    }

    template <class T>
    void pushInstance(const T &instance, const BatchConfig &config)
    {
        std::size_t batch_type_id = m_type2batch_id.at(typeid(T));
        BatchHolderFlat &batch_holder = m_batches.at(batch_type_id);
        BatchConfigs &configs = m_batch_configs.at(batch_type_id);

        std::size_t batch_holder_id = std::find(begin(configs), end(configs), config) - begin(configs);
        if (batch_holder_id == batch_holder.size()) [[unlikely]]
        {
            batch_holder.emplace_back(config, m_batch_makers.at(batch_type_id)());
            configs.push_back(config);
        }

        batch_holder.at(batch_holder_id).second->addInstance(&instance, sizeof(T));
    }

    template <class T>
    void pushVertex(const T &vertex, const BatchConfig &config)
    {
        pushVertices(&vertex, 1, config);
    }
    template <class T>
    void pushVertices(const std::vector<T> &vertex, const BatchConfig &config)
    {
        pushVertices(vertex.data(), vertex.size(), config);
    }
    template <class T>
    void pushVertices(const T *vertices, std::size_t vertex_count, const BatchConfig &config)
    {
        std::size_t batch_type_id = m_type2batch_id.at(typeid(T));
        BatchHolderFlat &batch_holder = m_batches.at(batch_type_id);
        BatchConfigs &configs = m_batch_configs.at(batch_type_id);

        std::size_t batch_holder_id = std::find(begin(configs), end(configs), config) - begin(configs);
        if (batch_holder_id == batch_holder.size()) [[unlikely]]
        {
            batch_holder.emplace_back(config, m_batch_makers.at(batch_type_id)());
            configs.push_back(config);
        }

        m_batches.at(batch_type_id).at(batch_holder_id).second->addVertices(vertices, vertex_count * sizeof(T));
    }

    template <class VertexT, class InstanceT>
    void registerBatch(BatchMaker maker)
    {
        m_type2batch_id[typeid(VertexT)] = m_batches.size();
        m_type2batch_id[typeid(InstanceT)] = m_batches.size();

        m_batches.push_back({});
        m_batch_configs.push_back({});
        m_batch_makers.push_back(maker);
    }

    template <class DrawableT>
    void registerBatch(BatchMaker maker)
    {
        assert(DrawableT::ID != std::numeric_limits<decltype(DrawableT::ID)>::max());
        if (DrawableT::ID >= m_drawable_type_batch_id.size())
        {
            m_drawable_type_batch_id.resize(DrawableT::ID + 1);
        }
        m_drawable_type_batch_id.at(DrawableT::ID) = m_batches.size();

        m_batches.push_back({});
        m_batch_configs.push_back({});
        m_batch_makers.push_back(maker);
    }

private:
    std::unordered_map<std::type_index, std::size_t> m_type2batch_id;

    std::vector<std::size_t> m_drawable_type_batch_id;
    std::vector<std::size_t> m_vertex_type_batch_id;

    std::vector<BatchHolderFlat> m_batches;
    std::vector<BatchConfigs> m_batch_configs;
    std::vector<BatchMaker> m_batch_makers;
};

