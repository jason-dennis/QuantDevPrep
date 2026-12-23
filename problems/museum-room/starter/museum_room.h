#pragma once

class MuseumRoom {
public:
    // Waits until no cleaner is in the room.
    void enter_visitor() {}
    void leave_visitor() {}

    // Waits until the room is empty.
    void enter_cleaner() {}
    void leave_cleaner() {}
};
