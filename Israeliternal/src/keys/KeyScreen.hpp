#pragma once

namespace KeyScreen {
    // Returns true when the user is authenticated and we should proceed
    bool Render();

    // True once a valid key has been accepted
    bool IsAuthenticated();
}
