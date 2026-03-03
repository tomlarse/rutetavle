#pragma once

#include "api.h"

// Initialize the e-ink display hardware
void displayInit();

// Render the departure board with two columns
void displayRender(const DepartureData& data);

// Show an error/status message on the display
void displayShowMessage(const char* title, const char* message);
