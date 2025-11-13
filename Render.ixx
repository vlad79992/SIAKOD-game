export module Render;

import "SFML/Graphics.hpp";
import "SFML/System.hpp";
import "SFML/Window.hpp";
import "SFML/Config.hpp";

import <thread>;
import <mutex>;
import <iostream>;
import <vector>;
import <algorithm>;

struct PointGrid
{
    sf::VertexArray vertices;
    int width, height;
    float cellSize;
    float pointSize;
    float offsetX, offsetY;

    PointGrid(float size, float step, float offX = 0.f, float offY = 0.f);
    void draw(sf::RenderWindow& window);
    void updateGrid(int w, int h);
};

export class Render	
{
private:
    float cellSize = 50.f;
    float pointSize = 10.f;
	sf::RenderWindow window;
	sf::Color backgroundColor;
    PointGrid grid;
    std::mutex mtx;
    bool running = true;

    void handleInput();
    void drawHoveredLines(sf::RenderWindow& window, const sf::Vector2f& mousePos);
public:
	Render(sf::Vector2u windowSize)
        : grid(pointSize, cellSize, 25.f, 25.f)
	{
		sf::VideoMode videoMode;
		videoMode.size = windowSize;
		window = sf::RenderWindow(videoMode, "SIAKOD game");
		window.setFramerateLimit(60);

		backgroundColor = sf::Color(30, 30, 30);
        
        int cols = (windowSize.x - 2 * grid.offsetX) / cellSize + 1;
        int rows = (windowSize.y - 2 * grid.offsetY) / cellSize + 1;
        grid.updateGrid(cols, rows);
	}
    void Run();
};

PointGrid::PointGrid(float size, float step, float offX, float offY)
    : cellSize(step), pointSize(size), offsetX(offX), offsetY(offY)
{
    updateGrid(1, 1);
}

void PointGrid::draw(sf::RenderWindow& window)
{
    window.draw(vertices);
}

void PointGrid::updateGrid(int w, int h)
{
    width = w;
    height = h;

    vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
    vertices.resize(width * height * 6);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float posX = offsetX + x * cellSize;
            float posY = offsetY + y * cellSize;

            sf::Vertex* quad = &vertices[(y * width + x) * 6];

            quad[0].position = sf::Vector2f(posX, posY);
            quad[1].position = sf::Vector2f(posX + pointSize, posY);
            quad[2].position = sf::Vector2f(posX + pointSize, posY + pointSize);

            quad[3].position = sf::Vector2f(posX, posY);
            quad[4].position = sf::Vector2f(posX + pointSize, posY + pointSize);
            quad[5].position = sf::Vector2f(posX, posY + pointSize);

            for (int i = 0; i < 6; ++i)
            {
                quad[i].color = sf::Color::White;
            }
        }
    }
}

void Render::handleInput()
{
    while (running)
    {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Equal)) // +
        {
            mtx.lock();
            float newSize = cellSize + .5f;
            float newPointSize = pointSize + .1f;
            if (newSize <= 100.f && pointSize <= 20)
            {
                cellSize = newSize;
                pointSize = newPointSize;
                grid.cellSize = cellSize;
                grid.pointSize = pointSize;
                sf::Vector2u newSize = window.getSize();
                int newCols = (newSize.x - 2 * grid.offsetX) / cellSize + 2;
                int newRows = (newSize.y - 2 * grid.offsetY) / cellSize + 2;
                grid.updateGrid(newCols, newRows);
            }
            mtx.unlock();
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Hyphen)) // -
        {
            mtx.lock();
            float newCellSize = cellSize - .5f;
            float newPointSize = pointSize - .1f;
            if (newCellSize >= 10.f && pointSize >= 2)
            {
                cellSize = newCellSize;
                pointSize = newPointSize;
                grid.cellSize = cellSize;
                grid.pointSize = pointSize;
                sf::Vector2u newSize = window.getSize();
                int newCols = (newSize.x - 2 * grid.offsetX) / cellSize + 2;
                int newRows = (newSize.y - 2 * grid.offsetY) / cellSize + 2;
                grid.updateGrid(newCols, newRows);
            }
            mtx.unlock();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void Render::drawHoveredLines(sf::RenderWindow& window, const sf::Vector2f& mousePos)
{
    auto distSq = [](sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) {
        sf::Vector2f ab = b - a;
        float lenABsq = ab.x * ab.x + ab.y * ab.y;

        if (lenABsq == 0.0f) {
            sf::Vector2f diff = p - a;
            return diff.x * diff.x + diff.y * diff.y;
        }

        sf::Vector2f ap = p - a;
        float dot = ap.x * ab.x + ap.y * ab.y;

        if (dot <= 0.0f) return ap.x * ap.x + ap.y * ap.y;
        if (dot >= lenABsq) {
            sf::Vector2f bp = p - b;
            return bp.x * bp.x + bp.y * bp.y;
        }

        float ratio = dot / lenABsq;
        sf::Vector2f projection = a + ab * ratio;
        sf::Vector2f diff = p - projection;
        return diff.x * diff.x + diff.y * diff.y;
        };

    const float hoverThreshold = 15.0f;
    const float hoverThresholdSq = hoverThreshold * hoverThreshold;
    const sf::Color hoverColor(129, 213, 74);
    const float lineWidth = pointSize;

    struct CandidateLine {
        sf::Vector2f start;
        sf::Vector2f end;
        float distanceSq;
    };
    std::vector<CandidateLine> candidates;

    // Определяем текущую ячейку сетки
    int col = static_cast<int>((mousePos.x - grid.offsetX) / grid.cellSize);
    int row = static_cast<int>((mousePos.y - grid.offsetY) / grid.cellSize);

    // Верхняя горизонтальная линия
    if (row >= 0 && row < grid.height && col >= 0 && col < grid.width - 1) {
        sf::Vector2f start(grid.offsetX + col * grid.cellSize, grid.offsetY + row * grid.cellSize);
        sf::Vector2f end(grid.offsetX + (col + 1) * grid.cellSize, grid.offsetY + row * grid.cellSize);
        float dSq = distSq(mousePos, start, end);
        if (dSq <= hoverThresholdSq) {
            candidates.push_back({ start, end, dSq });
        }
    }

    // Нижняя горизонтальная линия
    if (row + 1 >= 0 && row + 1 < grid.height && col >= 0 && col < grid.width - 1) {
        sf::Vector2f start(grid.offsetX + col * grid.cellSize, grid.offsetY + (row + 1) * grid.cellSize);
        sf::Vector2f end(grid.offsetX + (col + 1) * grid.cellSize, grid.offsetY + (row + 1) * grid.cellSize);
        float dSq = distSq(mousePos, start, end);
        if (dSq <= hoverThresholdSq) {
            candidates.push_back({ start, end, dSq });
        }
    }

    // Левая вертикальная линия
    if (col >= 0 && col < grid.width && row >= 0 && row < grid.height - 1) {
        sf::Vector2f start(grid.offsetX + col * grid.cellSize, grid.offsetY + row * grid.cellSize);
        sf::Vector2f end(grid.offsetX + col * grid.cellSize, grid.offsetY + (row + 1) * grid.cellSize);
        float dSq = distSq(mousePos, start, end);
        if (dSq <= hoverThresholdSq) {
            candidates.push_back({ start, end, dSq });
        }
    }

    // Правая вертикальная линия
    if (col + 1 >= 0 && col + 1 < grid.width && row >= 0 && row < grid.height - 1) {
        sf::Vector2f start(grid.offsetX + (col + 1) * grid.cellSize, grid.offsetY + row * grid.cellSize);
        sf::Vector2f end(grid.offsetX + (col + 1) * grid.cellSize, grid.offsetY + (row + 1) * grid.cellSize);
        float dSq = distSq(mousePos, start, end);
        if (dSq <= hoverThresholdSq) {
            candidates.push_back({ start, end, dSq });
        }
    }

    if (!candidates.empty()) {
        auto closest = *std::min_element(candidates.begin(), candidates.end(),
            [](const CandidateLine& a, const CandidateLine& b) {
                return a.distanceSq < b.distanceSq;
            });

        sf::RectangleShape lineShape;
        lineShape.setFillColor(hoverColor);

        if (std::abs(closest.start.y - closest.end.y) < 0.01f) {  // Горизонтальная линия
            float length = closest.end.x - closest.start.x;
            lineShape.setSize(sf::Vector2f(length, lineWidth / 2));
            lineShape.setPosition({ closest.start.x, closest.start.y + lineWidth / 4 });
        }
        else if (std::abs(closest.start.x - closest.end.x) < 0.01f) {  // Вертикальная линия
            float length = closest.end.y - closest.start.y;
            lineShape.setSize(sf::Vector2f(lineWidth / 2, length));
            lineShape.setPosition({ closest.start.x + lineWidth / 4, closest.start.y});
        }

        window.draw(lineShape);
    }
}

void Render::Run()
{
    std::thread inputThread = std::thread(&Render::handleInput, this);

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                running = false;
                window.close();
            }
            else if (event->is<sf::Event::Resized>())
            {
                mtx.lock();
                sf::Vector2u newSize = window.getSize();
                int newCols = (newSize.x - 2 * grid.offsetX) / cellSize + 1;
                int newRows = (newSize.y - 2 * grid.offsetY) / cellSize + 1;
                grid.updateGrid(newCols, newRows);

                window.setSize(newSize);
                mtx.unlock();
            }
        }

        window.clear(backgroundColor);
        mtx.lock();

        if (window.hasFocus())
        {
            sf::Vector2i mousePos = sf::Mouse::getPosition(window);
            sf::Vector2u windowSize = window.getSize();

            if (mousePos.x >= 0 && mousePos.x < static_cast<int>(windowSize.x) &&
                mousePos.y >= 0 && mousePos.y < static_cast<int>(windowSize.y))
            {
                sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePos);
                drawHoveredLines(window, mouseWorld);
            }
        }
        grid.draw(window);

        mtx.unlock();
        window.display();
    }

    if (inputThread.joinable()) { inputThread.join(); }
}
