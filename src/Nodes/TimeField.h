#ifndef TIMEFIELD_H
#define TIMEFIELD_H

#include <CZ/AK/Nodes/AKNumberField.h>
#include <Shared/Schedule.h>

/**
 * @brief A time of the day, like macOS's time fields with a stepper: "07:30".
 *
 * Its value is in minutes (Schedule::Minute). The arrows change it by 15 minutes (an hour with
 * Shift) and go past midnight; "7:30", "1930" or "7:30 pm" can be typed.
 */
class TimeField final : public CZ::AKNumberField
{
public:
    explicit TimeField(CZ::AKNode *parent = nullptr) noexcept;

    Schedule::Minute minute() const noexcept { return Schedule::Minute(value()); }
    void setMinute(Schedule::Minute minute) noexcept { setValue(minute); }
};

#endif // TIMEFIELD_H
