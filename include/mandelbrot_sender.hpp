#pragma once

#include "mandelbrot_fractal_utils.hpp"
#include "types_sfml.hpp"

#include <print>
#include <stdexec/execution.hpp>

using namespace std::chrono_literals;
namespace ex = stdexec;

namespace mandelbrot {

static auto MakeComputeSender(RenderSettings settings, ViewPort viewport) {
    static AvrTimeCounter time_counter;

    return ex::then([=](FrameBuffer *fb) {
               if (fb) {
                   time_counter.Start();

                   const auto width = fb->width;
                   const auto height = fb->height;

                   for (uint32_t y = 0; y < height; ++y) {
                       for (uint32_t x = 0; x < width; ++x) {
                           const auto c = Pixel2DToComplex(x, y, viewport, width, height);
                           const auto iterations =
                               CalculateIterationsForPoint(c, settings.max_iterations, settings.escape_radius);
                           const auto color = IterationsToColor(iterations, settings.max_iterations);

                           const auto idx = (y * width + x) * 4;
                           fb->rgba[idx] = color.r;
                           fb->rgba[idx + 1] = color.g;
                           fb->rgba[idx + 2] = color.b;
                           fb->rgba[idx + 3] = 255;
                       }
                   }
               }
               return fb;
           }) |
           ex::then([](FrameBuffer *fb) {
               if (fb) {
                   time_counter.End();
                   if (time_counter.Count() % 10 == 0) {
                       std::println("\nAverage compute time: {} ms over {} frames", time_counter.GetAvr(),
                                    time_counter.Count());
                   }
               }
               return fb;
           });
}

}  // namespace mandelbrot
