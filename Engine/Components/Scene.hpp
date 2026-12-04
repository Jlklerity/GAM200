/**
 * @file  Scene.hpp
 * @author Jeremy Lim
 * @brief Base class for a game scene: owns its GameObjects, tile maps and cameras, which the engine draws.
 */
#pragma once
#include "GameObjects/GameObject.hpp"
#include "Renderer/Text/Font.hpp"
#include "GameObjects/TextObject.hpp"
#include "GameObjects/TileMapObject.hpp"
#include "GameObjects/LightObject.hpp"
#include "Components/Camera2D.hpp"
#include "Components/CollisionCore.hpp"
#include "GameObjects/GridObject.hpp"
#include <deque>
#include <string>

// A level or screen of the game. Create GameObjects, tile maps and cameras in InitModel, change them in
// Update; after every Update the engine draws all tile maps and GameObjects through every camera, in
// creation order.
class Scene
{
public:
    virtual ~Scene() = default;

    // Called once at start-up: load assets and create GameObjects and cameras.
    virtual void Init() {}
    // Called every frame with the time since the last frame, in seconds.
    virtual void Update(float /*dt*/) {}
    // Called at start-up and whenever the window size changes. Cameras adjust on their own.
    virtual void Resize(int /*width*/, int /*height*/) {}
    // Called once on shutdown, while the GL context still exists.
    virtual void CleanUp() {}

    // Adds an GameObject to the scene. The reference stays valid until the scene shuts down.
    GameObject& CreateGameObject(MaterialPtr material, Vector2 position, Vector2 scale = Vector2{1.0f},
                                 SortingLayer layer = SortingLayer::Objects, ColliderType shape = ColliderType::Rectangle);
    // Removes every GameObject, for example before loading a saved scene. References to GameObjects,
    // including any your scene keeps, are no longer valid afterwards.
    void DestroyAllGameObjects() noexcept;
    // Adds a camera covering the whole window. Cameras created later draw on top of earlier ones.
    // The reference stays valid until the scene shuts down.
    Camera2D& CreateCamera();

    LightObject& CreateLight(Vector2 position = Vector2{0.0f});


    // Loads tilemaps/<csvFileName> and adds it to the scene as a tile map. Its bottom-left corner is
    // at `position` and every cell is `cell_size` world units wide. It has no TileMapRenderer yet, so
    // it is not drawn until AddTileMapRenderer is called. If the file is missing or invalid, the
    // reason is logged and an empty 0 x 0 map is added instead, so the returned reference is always
    // safe to use. The reference stays valid until the scene shuts down.
    TileMapObject& CreateTileMapObject(std::string const& csv_file_name, MaterialPtr material, int tile_size_in_pixels,
                                 Vector2 position = {0.0f, 0.0f}, float cell_size = 1.0f);

    TextObject&    CreateText(FontPtr const& fontfilename, std::string text = {"Text Here"}, 
                              Vector2 position = Vector2{0.0f}, float font_size = 1.0f, 
                              SortingLayer layer = SortingLayer::Objects);   

    [[nodiscard]] std::deque<GameObject> const& GetGameObjects() const noexcept;
    // The GameObject at `index` in GetGameObjects, to change it. `index` must be below GetGameObjects().size().
    [[nodiscard]] GameObject& GetGameObjects(std::size_t index);
    [[nodiscard]] std::deque<Camera2D> const& GetCameras() const noexcept;
    [[nodiscard]] std::deque<TileMapObject> const& GetTileMaps() const noexcept;
    // The tile map at `index` in GetTileMaps, to change it. `index` must be below GetTileMaps().size().
    [[nodiscard]] TileMapObject& GetTileMap(std::size_t index);
    [[nodiscard]] std::deque<TextObject> const&    GetText() const noexcept;
    [[nodiscard]] std::deque<LightObject> const& GetLights() const noexcept;
    // The light at `index` in GetLights, to change it. `index` must be below GetLights().size().
    [[nodiscard]] LightObject& GetLight(std::size_t index);

    void                  SetAmbientLight(Vector3 ambient) noexcept;
    [[nodiscard]] Vector3 GetAmbientLight() const noexcept;

    // The app keeps running while this is true; set m_running = false to quit.
    [[nodiscard]] constexpr bool IsRunning() const noexcept
    {
        return m_running;
    }

protected:
    bool m_running = true;

private:
    friend class Application;
    // Releases every GameObject, tile map and camera. Called by Application after CleanUp.
    void DestroyAll() noexcept;
    // Reloads every tile map whose CSV was saved since the last call. Called by Application.
    void ReloadChangedTileMaps();

    // deque: adding items never moves existing ones, so references handed out stay valid.
    std::deque<GameObject>   m_gameobjects;
    std::deque<Camera2D> m_cameras;
    std::deque<TileMapObject> m_tileMaps;
    std::deque<TextObject>    m_texts;
    std::deque<LightObject>   m_lights;
    Vector3                   m_ambient{1.0f};
    GridObjectPtr             m_grid = nullptr;
};
