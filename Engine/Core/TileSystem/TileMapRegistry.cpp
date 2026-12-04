#include "TileMapRegistry.hpp"
#include "TileMapParser.hpp"


bool TileMapRegistry::LoadTileMap(std::string const& map_name, std::string const& csv_path)    
{
    // Use your existing stateless parser to fetch the data
    if (auto data = TileMapParser::LoadCSV(csv_path))
    {
        m_loadedTileMaps[map_name] = std::move(*data);
        return true;
    }
    return false; // File missing or corrupt
}

TileMapData const* TileMapRegistry::GetTileMap(std::string const& map_name) const
{
    auto it = m_loadedTileMaps.find(map_name);
    if (it != m_loadedTileMaps.end())
    {
        return &(it->second);
    }
    return nullptr; // Map wasn't loaded
}

void TileMapRegistry::UnloadTileMap(std::string const& map_name) 
{
    m_loadedTileMaps.erase(map_name); 
}

void TileMapRegistry::ClearAllTileMaps() 
{ 
    m_loadedTileMaps.clear();
}

