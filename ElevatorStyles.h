#ifndef ELEVATORSTYLES_H
#define ELEVATORSTYLES_H

#include <QString>

namespace ElevatorStyles {

inline QString floorLabelStyle() {
    return "font-size: 20px; font-weight: bold; padding: 8px; "
           "background-color: #1e293b; color: #f8fafc; border-radius: 6px;";
}

inline QString queueLabelStyle() {
    return "font-size: 13px; padding: 6px; "
           "background-color: #f1f5f9; color: #0f172a; border-radius: 6px;";
}

inline QString normalTextStyle() {
    return "font-size: 13px; font-weight: 500; padding: 6px; color: #ffffff;";
}

inline QString weightStyle(bool overloaded) {
    if (overloaded) {
        return "font-size: 13px; font-weight: bold; padding: 6px; "
               "background-color: #fee2e2; color: #b91c1c; border-radius: 6px;";
    }
    return "font-size: 13px; font-weight: bold; padding: 6px; "
           "background-color: #dcfce7; color: #166534; border-radius: 6px;";
}

inline QString doorStyle(bool isOpen) {
    if (isOpen) {
        return "font-size: 13px; font-weight: bold; padding: 6px; "
               "background-color: #fef3c7; color: #92400e; border-radius: 6px;";
    }
    return "font-size: 13px; font-weight: bold; padding: 6px; "
           "background-color: #e2e8f0; color: #334155; border-radius: 6px;";
}

inline QString doorButtonStyle() {
    return "padding: 6px 10px; font-weight: bold; border-radius: 5px;";
}

inline QString stopButtonStyle() {
    return "padding: 8px 12px; font-weight: bold; "
           "background-color: #dc2626; color: white; border-radius: 6px;";
}

}

#endif
