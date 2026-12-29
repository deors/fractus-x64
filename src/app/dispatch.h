#ifndef FRACTUS_APP_DISPATCH_H
#define FRACTUS_APP_DISPATCH_H

#include "app/state.h"

void fractus_app_dispatch(fractus_app_state *state);
void fractus_app_draw_mandelbrot(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_mandelbrot_dem(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_julia(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_julia_dem(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_biomorph(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_rectangular(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_fractint(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_circular(fractus_app_state *state, fractus_drawing_frame *frame);
int fractus_app_projection_right_click(fractus_app_state *state);
void fractus_app_draw_projection(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_graphic(fractus_app_state *state, fractus_drawing_frame *frame);
void fractus_app_draw_palette(fractus_app_state *state);

#endif
