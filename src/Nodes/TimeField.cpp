#include <Nodes/TimeField.h>

using namespace CZ;

TimeField::TimeField(AKNode *parent) noexcept : AKNumberField(0, 24 * 60 - 1, 0, parent)
{
    setStep(15, 60);
    setWraps(true);
    setFieldWidth(50.f);
    setFormat([](double value){ return Schedule::Format(Schedule::Minute(value)); },
              [](const std::string &text) -> std::optional<double> {
                  if (const auto minute { Schedule::Parse(text) })
                      return *minute;
                  return std::nullopt;
              });
}
