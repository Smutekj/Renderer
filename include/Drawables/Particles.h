#pragma once

#include "Vertex.h"
#include "Vector2.h"
#include "Texture.h"
#include "Sprite.h"
#include "Renderer.h"

#include "Utils/ObjectPool.h"

#include <functional>
#include <span>

class ShaderProgram;

//! \struct Particle
//! \brief contains data used in particle drawing + lifetime management
struct Particle
{
    utils::Vector2f pos;
    utils::Vector2f vel = {0, 0};
    utils::Vector2f acc = {0, 0};
    utils::Vector2f scale = {1, 1};
    float angle = 0.f;
    Color color = {0, 0, 0, 1};
    float life_time = 1.f;
    float time = 0;
    float corner_radius = 0.2f;

    Particle() = default;
    virtual ~Particle() = default;

    Particle(utils::Vector2f init_pos, utils::Vector2f init_vel, utils::Vector2f acc = {0, 0}, utils::Vector2f scale = {1, 1},
             Color color = {0, 0, 1, 1}, float life_time = 69);
};

class Renderer;

//! \class Particles
//! \brief contains a managed array of particles
//! takes care of their lifetimes and kills particles who are too old
//! can specify integration step using the setUpdaterFull(...) method
//! spawning of particles can be controlled using the setEmitter(...) method
//! both of them take a single lambda function
class Particles
{

public:
    explicit Particles(std::size_t n_max_particles = 100);
    virtual ~Particles() = default;

    void update(float dt);

    virtual void draw(Renderer &target);

    void setSpawnPos(utils::Vector2f pos);
    utils::Vector2f getSpawnPos() const;

    void setInitColor(Color color);
    void setFinalColor(Color color);

    void setRepeat(bool repeats);
    bool getRepeat() const;

    void setPeriod(float period);
    int getPeriod() const;

    void setUpdater(std::function<void(Particle &, float dt)> new_updater);
    void setUpdaterFull(std::function<void(std::vector<Particle> &, int, float)> new_updater);
    void setEmitter(std::function<Particle(utils::Vector2f)> new_emitter);
    void setOnParticleDeathCallback(std::function<void(Particle &)> new_updater);

    void setShader(ShaderProgram &shader);
    void clear();

public:
    Color m_init_color;
    Color m_final_color;
    utils::Vector2f m_spawn_pos;
    std::function<void(std::vector<Particle> &, int, float)> m_updater_full;
    bool m_active = true;

    ShaderProgram *p_shader = nullptr;

private:
    void integrate(float dt);
    void destroyDeadParticles();
    void createParticle();

protected:
    std::function<void(Particle &, float)> m_updater = [](Particle &, float) {};
    std::function<void(Particle &)> m_on_particle_death = [](Particle &) {};
    std::function<Particle(utils::Vector2f)> m_emitter = [](utils::Vector2f)
    { return Particle{}; };

    utils::VectorMap<Particle> m_particle_pool;

    float m_spawn_period = 0.03; //!< m_spawn_period secs need to pass for one particle
    float m_spawn_timer = 0;     //!< measures frames since last spawn

    bool m_repeats = true; //!< true if particles should be created continuously
    size_t n_spawned = 0;  //!< number of live particles

    float m_lifetime = 1.f; //!< maximum time of life of the particle in seconds (when particle lives this long, it gets killed)
};

//! \class TexturedParticles
//! \brief probably not working at the moment :(
//! \todo will fix when necessary
class TexturedParticles : public Particles
{

public:
    explicit TexturedParticles(int n_parts = 30);
    TexturedParticles(Texture &texture, int n_parts = 30);

    virtual void draw(Renderer &r) override;
    void setTexture(Texture &texture);

private:
    Texture *m_texture = nullptr;
};

class SpriteParticles
{
public:
    struct ParticleData
    {
        Sprite image;
        utils::Vector2f vel = {0, 0};
        utils::Vector2f acc = {0, 0};
        Color color = {0, 0, 0, 1};
        float life_time = 1.f;
        float time = 0;
    };

public:
    SpriteParticles(Sprite sprite, int n_parts = 30);

    void draw(Renderer &r);
    void setSprite(Sprite sprite);

    void update(float dt);

private:
    void destroyDead();
    void createParticle();
    void integrate(float dt);
    void spawn(float dt);

public:
    std::function<void(ParticleData &, float)> updater = [](auto &, float) {};
    std::function<void(ParticleData &)> on_particle_death = [](auto &) {};
    std::function<ParticleData(utils::Vector2f)> emitter = [](utils::Vector2f)
    { return ParticleData{}; };

    float spawn_period = 0.03; //!< m_spawn_period secs need to pass for one particle
    bool repeats = true;       //!< true if particles should be created continuously
    utils::Vector2f spawn_pos;

private:
    Sprite m_prototype;

    utils::VectorMap<ParticleData> m_particle_pool;

    float m_spawn_timer = 0;                   //!< measures frames since last spawn
    size_t m_live_count = 0;                   //!< number of live particles
    std::string m_shader_id = "SpriteDefault"; //!< shader id
};

template <class Drawable>
class Particles2
{
public:
    struct Particle
    {
        Drawable instance;
        float age = 0.f;
        Vec2 vel;
        Vec2 acc;
    };

    using UpdateFn = std::function<void(std::span<Particle>, float dt)>;
    using EmitterFn = std::function<Particle(Vec2, float t)>;

public:
    Particles2(UpdateFn updater,
               EmitterFn emitter,
               std::size_t particles_max_count = 100)
        : updater(updater),
          emitter(emitter),
          m_particle_pool(particles_max_count)
    {
    }

    void update(float dt);
    void draw(Renderer &target);
    void clear();

public:
    utils::Vector2f pos;
    ShaderProgram *p_shader = nullptr;
    TextureArray textures = {};

    float spawn_period = 0.03f; //!< m_spawn_period secs need to pass for one particle

    bool repeats = true; //!< true if particles should be created repeatedly
    bool active= true;

    UpdateFn updater;
    EmitterFn emitter;

private:
    utils::VectorMap<Particle> m_particle_pool;
    float m_spawn_timer = 0; //!< measures frames since last spawn
};

template <class Drawable>
void Particles2<Drawable>::update(float dt)
{
    if (!active)
    {
        return;
    }
    assert(emitter);
    assert(updater);

    m_spawn_timer += dt;
    int particles_to_spawn = std::floor((m_spawn_timer + dt) / spawn_period) - std::floor(m_spawn_timer / spawn_period);

    //! take into account non-repeating systems
    particles_to_spawn *= (repeats || m_particle_pool.size() < m_particle_pool.capacity());
    if (!repeats &&
        (particles_to_spawn + m_particle_pool.size() > m_particle_pool.capacity()))
    {
        particles_to_spawn = m_particle_pool.capacity() - m_particle_pool.size();
    }

    for (int i = 0; i < particles_to_spawn; ++i)
    {
        Particle new_particle = emitter(pos, m_spawn_timer);
        m_particle_pool.insert(new_particle);
    }
    m_spawn_timer -= std::floor(m_spawn_timer / spawn_period) * spawn_period;

    updater(m_particle_pool.getSpan(), dt);

    //! destroy dead particles
    std::vector<Particle> &particles = m_particle_pool.getData();
    size_t p_ind = 0;
    while (p_ind < m_particle_pool.size())
    {
        Particle &particle = particles[p_ind];
        if (particle.age > particle.life_time)
        {
            m_particle_pool.removeByEntityInd(m_particle_pool.getEntityInd(p_ind));
        }
        else
        {
            p_ind++;
        }
    }
}

template <class Drawable>
void Particles2<Drawable>::clear()
{
    m_particle_pool.clear();
    m_spawn_timer = 0.f;
}

template <class Drawable>
void Particles2<Drawable>::draw(Renderer &canvas)
{
    std::span<Particle> particles = m_particle_pool.getSpan();
    std::size_t particle_count = m_particle_pool.size();

    for (std::size_t p_ind = 0; p_ind < particle_count; ++p_ind)
    {
        Particle &particle = particles[p_ind];
        canvas.drawBatched(particle.instance, textures, p_shader);
    }
}