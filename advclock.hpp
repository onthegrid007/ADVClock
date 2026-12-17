/*
*   BSD 3-Clause License, see file labled 'LICENSE' for the full License.
*   Copyright (c) 2026, Peter Ferranti
*   All rights reserved.
*/

#ifndef ADVCLOCK_HPP_
#define ADVCLOCK_HPP_

#include "vendor/Timestamp/timestamp.hpp"

#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#ifdef _ADVClock_STATIC_INSTANCE_TYPE_OVERRIDE
    typedef _ADVClock_STATIC_INSTANCE_TYPE_OVERRIDE GlobalClockType;
#else
    typedef std::chrono::steady_clock GlobalClockType;
#endif

inline const _Timestamp<
    GlobalClockType,
    std::uint64_t
> GLOBAL_CLOCK{};

template<
    typename C = GlobalClockType,
    typename T = std::uint64_t,
    typename D = std::chrono::duration<T, std::nano>
>
class _ADVClock : public _Timestamp<C, T, D> {
    public:
        typedef C ClockType;
        typedef D Duration;
        typedef _Timestamp<ClockType, T, Duration> TS;

        typedef typename ClockType::time_point TimePoint;
        typedef typename ClockType::duration NativeDuration;

    private:
        static TimePoint epoch() {
            if constexpr (
                std::is_same_v<ClockType, GlobalClockType>
            ) {
                return std::chrono::time_point_cast<
                    NativeDuration
                >(GLOBAL_CLOCK);
            }
            else {
                static const TimePoint origin{now()};
                return origin;
            }
        }

    public:
        static TimePoint now() {
            return ClockType::now();
        }

        _ADVClock() :
            TS(std::chrono::time_point_cast<Duration>((epoch(), now()))) {}

        explicit constexpr _ADVClock(const TS& ts) :
            TS(ts) {}

        enum Precision : std::uint8_t {
            NanoS = 0,
            MicroS,
            MilliS,
            Seconds,
            Minutes,
            Hours,
            Days,
            Weeks,
            Months,
            Years
        };

        Duration beginDur() const {
            const auto origin{epoch()};

            return std::chrono::duration_cast<Duration>(
                std::chrono::time_point_cast<NativeDuration>(
                    static_cast<const typename TS::TP&>(*this)
                ) - origin
            );
        }

        Duration nowDur() const {
            const auto origin{epoch()};

            return std::chrono::duration_cast<Duration>(
                now() - origin
            );
        }

        void tare() {
            *static_cast<typename TS::TP*>(this) =
                std::chrono::time_point_cast<Duration>(now());
        }

        Duration elapsedDur(const bool tareClock = false) {
            const auto current{now()};

            const auto begin{
                std::chrono::time_point_cast<NativeDuration>(
                    static_cast<const typename TS::TP&>(*this)
                )
            };

            const auto result{
                std::chrono::duration_cast<Duration>(
                    current - begin
                )
            };

            if (tareClock) {
                *static_cast<typename TS::TP*>(this) =
                    std::chrono::time_point_cast<Duration>(
                        current
                    );
            }

            return result;
        }

        T elapsed(const bool tareClock = false) {
            return static_cast<T>(
                elapsedDur(tareClock).count()
            );
        }

        template<
            typename R,
            typename Rep = std::uint64_t,
            typename Period = std::nano
        >
        static R elapsedRuntimeCast(
            std::chrono::duration<Rep, Period> duration,
            Precision precision = NanoS
        ) {
            const auto seconds{
                std::chrono::duration<
                    long double
                >(duration).count()
            };

            switch (precision) {
                case NanoS:
                    return static_cast<R>(seconds * 1e9L);

                case MicroS:
                    return static_cast<R>(seconds * 1e6L);

                case MilliS:
                    return static_cast<R>(seconds * 1e3L);

                case Seconds:
                    return static_cast<R>(seconds);

                case Minutes:
                    return static_cast<R>(seconds / 60.0L);

                case Hours:
                    return static_cast<R>(seconds / 3600.0L);

                case Days:
                    return static_cast<R>(seconds / 86400.0L);

                case Weeks:
                    return static_cast<R>(seconds / 604800.0L);

                case Months:
                    return static_cast<R>(
                        seconds / (86400.0L * 365.24L / 12.0L)
                    );

                case Years:
                    return static_cast<R>(
                        seconds / (86400.0L * 365.24L)
                    );

                default:
                    return static_cast<R>(seconds * 1e9L);
            }
        }

        template<
            typename R,
            typename Rep = std::uint64_t,
            typename Period = std::nano
        >
        static R ElapsedRuntimeCast(
            std::chrono::duration<Rep, Period> duration,
            Precision precision = NanoS
        ) {
            return elapsedRuntimeCast<R>(
                duration,
                precision
            );
        }

        template<
            typename R,
            typename Rep = std::uint64_t
        >
        R elapsedRuntimeCast(
            Precision precision = NanoS,
            const bool tareClock = false
        ) {
            return elapsedRuntimeCast<R>(
                elapsedDur(tareClock),
                precision
            );
        }

        static std::string GetDateTime(
            const std::string& format
        ) {
            static std::mutex dateTimeMtx{};

            std::lock_guard lock(dateTimeMtx);

            const auto time{
                std::chrono::system_clock::to_time_t(
                    std::chrono::system_clock::now()
                )
            };

            const auto* localTime{std::localtime(&time)};

            if (!localTime) {
                throw std::runtime_error(
                    "Unable to retrieve local time"
                );
            }

            const auto dateTime{*localTime};

            std::stringstream stream{};

            stream << std::put_time(
                &dateTime,
                format.c_str()
            );

            return stream.str();
        }
};

typedef _ADVClock<> ADVClock;

#endif
