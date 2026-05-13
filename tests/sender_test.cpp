#include "sfml_events_handler.hpp"

#include <gtest/gtest.h>

namespace ex = stdexec;

class SfmlEventHandlerTest : public ::testing::Test {
protected:
    void SetUp() override {
        window = std::make_unique<sf::RenderWindow>(sf::VideoMode(800, 600), "TestWindow", sf::Style::None);
        window->setVisible(false);
        window->setVerticalSyncEnabled(false);

        render_settings = {.width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0};
        app_state = {};
        app_state.viewport = AppState::INITIAL_VIEWPORT;
    }

    void TearDown() override {
        if (window)
            window->close();
    }

    std::unique_ptr<sf::RenderWindow> window;
    RenderSettings render_settings;
    AppState app_state;
};

TEST_F(SfmlEventHandlerTest, RenderOnResize) {
    SfmlEventHandler handler(*window, render_settings, app_state);

    auto result = ex::sync_wait(handler | ex::then([]() {}));
    EXPECT_TRUE(result.has_value());
    EXPECT_TRUE(app_state.need_rerender);

    result = ex::sync_wait(handler | ex::then([]() {}));
    EXPECT_TRUE(result.has_value());
    EXPECT_FALSE(app_state.need_rerender);
}

TEST_F(SfmlEventHandlerTest, ZoomIn) {
    app_state.left_mouse_pressed = true;
    app_state.zoom_clock.restart();
    std::this_thread::sleep_for(std::chrono::milliseconds(SfmlEventHandler::ZOOM_INTERVAL_MS + 10));

    SfmlEventHandler handler(*window, render_settings, app_state);
    ex::sync_wait(handler);

    const auto old_width = AppState::INITIAL_VIEWPORT.x_max - AppState::INITIAL_VIEWPORT.x_min;
    const auto new_width = app_state.viewport.x_max - app_state.viewport.x_min;

    EXPECT_LT(new_width, old_width);
    EXPECT_TRUE(app_state.need_rerender);

    app_state.left_mouse_pressed = false;
    ex::sync_wait(handler);
    EXPECT_FALSE(app_state.need_rerender);
}

TEST_F(SfmlEventHandlerTest, ZoomOut) {
    app_state.right_mouse_pressed = true;
    app_state.zoom_clock.restart();
    std::this_thread::sleep_for(std::chrono::milliseconds(SfmlEventHandler::ZOOM_INTERVAL_MS + 10));

    SfmlEventHandler handler(*window, render_settings, app_state);
    ex::sync_wait(handler);

    const auto old_height = AppState::INITIAL_VIEWPORT.y_max - AppState::INITIAL_VIEWPORT.y_min;
    const auto new_height = app_state.viewport.y_max - app_state.viewport.y_min;

    EXPECT_GT(new_height, old_height);
    EXPECT_TRUE(app_state.need_rerender);

    app_state.right_mouse_pressed = false;
    ex::sync_wait(handler);
    EXPECT_FALSE(app_state.need_rerender);
}

TEST_F(SfmlEventHandlerTest, AutoZoom) {
    app_state.auto_zoom_enabled = true;

    SfmlEventHandler handler(*window, render_settings, app_state);

    app_state.zoom_clock.restart();
    std::this_thread::sleep_for(std::chrono::milliseconds(SfmlEventHandler::ZOOM_INTERVAL_MS + 10));

    ex::sync_wait(handler);

    EXPECT_TRUE(app_state.auto_zoom_enabled);
    EXPECT_TRUE(app_state.need_rerender);
}
