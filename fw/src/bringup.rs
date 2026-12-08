pub const RAIL_COUNT: usize = 3;

const START_TIMEOUT_MS: u32 = 1000;
const SETTLE_MS: u32 = 80;
const TOLERANCE_PERCENT: u32 = 5;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub enum RailState {
    #[cfg_attr(test, allow(dead_code))]
    Uninitialized,
    Off,
    WaitPg,
    Starting,
    On,
    Fault,
}

impl RailState {
    pub fn enabled(self) -> bool {
        matches!(self, Self::Starting | Self::On)
    }
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct RailSample {
    pub power_good: bool,
    pub fault: bool,
    pub measurement_valid: bool,
    pub millivolts: u16,
}

impl RailSample {
    fn healthy(self) -> bool {
        self.power_good && !self.fault && self.measurement_valid
    }

    fn overvoltage(self, nominal: u16) -> bool {
        u32::from(self.millivolts) * 100 > u32::from(nominal) * (100 + TOLERANCE_PERCENT)
    }

    fn voltage_in_range(self, nominal: u16) -> bool {
        u32::from(self.millivolts) * 100 >= u32::from(nominal) * (100 - TOLERANCE_PERCENT)
            && !self.overvoltage(nominal)
    }
}

pub struct Bringup {
    states: [RailState; RAIL_COUNT],
    state_since_ms: u32,
    next_rail: usize,
}

impl Bringup {
    pub fn new() -> Self {
        Self {
            states: [RailState::Off; RAIL_COUNT],
            state_since_ms: 0,
            next_rail: 0,
        }
    }

    pub fn states(&self) -> [RailState; RAIL_COUNT] {
        self.states
    }

    pub fn step(
        &mut self,
        now: u32,
        board_ready: bool,
        nominal_mv: [u16; RAIL_COUNT],
        samples: [RailSample; RAIL_COUNT],
    ) {
        use RailState::*;

        for ((state, sample), nominal) in self.states.iter_mut().zip(samples).zip(nominal_mv) {
            if !board_ready && *state != Fault {
                *state = Off;
            } else if *state == On && (!sample.healthy() || !sample.voltage_in_range(nominal)) {
                *state = Fault;
            }
        }

        if !board_ready {
            self.next_rail = 0;
            return;
        }

        let rail = self.next_rail;
        let Some(state) = self.states.get_mut(rail) else {
            return;
        };
        let sample = samples[rail];
        let nominal = nominal_mv[rail];
        let elapsed = now.wrapping_sub(self.state_since_ms);

        match *state {
            Off => {
                *state = WaitPg;
                self.state_since_ms = now;
            }
            WaitPg => {
                if sample.measurement_valid && sample.overvoltage(nominal) {
                    *state = Fault;
                } else if sample.healthy() {
                    *state = Starting;
                    self.state_since_ms = now;
                } else if elapsed >= START_TIMEOUT_MS {
                    *state = Fault;
                }
            }
            Starting => {
                if !sample.healthy() || sample.overvoltage(nominal) {
                    *state = Fault;
                } else if elapsed >= SETTLE_MS && sample.voltage_in_range(nominal) {
                    *state = On;
                } else if elapsed >= START_TIMEOUT_MS {
                    *state = Fault;
                }
            }
            Uninitialized => *state = Fault,
            On | Fault => self.next_rail += 1,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::{Bringup, RailSample, RailState::*};

    const NOMINAL: [u16; 3] = [5000, 12_000, 9000];
    const HEALTHY: [RailSample; 3] = [available(5000), available(12_000), available(9000)];

    const fn available(millivolts: u16) -> RailSample {
        RailSample {
            power_good: true,
            fault: false,
            measurement_valid: true,
            millivolts,
        }
    }

    #[test]
    fn starts_rails_in_order_after_confirming_charger_inhibit() {
        let mut bringup = Bringup::new();
        bringup.step(0, false, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [Off, Off, Off]);

        bringup.step(20, true, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [WaitPg, Off, Off]);
        assert!(!WaitPg.enabled());
        bringup.step(40, true, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [Starting, Off, Off]);
        assert!(Starting.enabled());
        bringup.step(119, true, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [Starting, Off, Off]);
        bringup.step(120, true, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [On, Off, Off]);
        assert!(On.enabled());

        for now in [140, 160, 180, 260, 280, 300, 320, 400] {
            bringup.step(now, true, NOMINAL, HEALTHY);
        }
        assert_eq!(bringup.states(), [On, On, On]);
    }

    #[test]
    fn latches_a_rail_fault_and_turns_other_rails_off_on_lost_inhibit() {
        let mut bringup = Bringup::new();
        for now in (0..=400).step_by(20) {
            bringup.step(now, true, NOMINAL, HEALTHY);
        }
        assert_eq!(bringup.states(), [On, On, On]);

        let mut samples = HEALTHY;
        samples[1].measurement_valid = false;
        bringup.step(420, true, NOMINAL, samples);
        assert_eq!(bringup.states(), [On, Fault, On]);
        assert!(!Fault.enabled());
        bringup.step(440, false, NOMINAL, HEALTHY);
        assert_eq!(bringup.states(), [Off, Fault, Off]);

        for now in (460..=860).step_by(20) {
            bringup.step(now, true, NOMINAL, HEALTHY);
        }
        assert_eq!(bringup.states(), [On, Fault, On]);
    }

    #[test]
    fn refuses_overvoltage_before_enabling_and_times_out_across_uptime_wrap() {
        let mut bringup = Bringup::new();
        let mut samples = HEALTHY;
        samples[0].millivolts = 5251;
        samples[1].power_good = false;
        for now in [u32::MAX - 60, u32::MAX - 40, u32::MAX - 20, u32::MAX] {
            bringup.step(now, true, NOMINAL, samples);
        }
        assert_eq!(bringup.states(), [Fault, WaitPg, Off]);
        bringup.step(998, true, NOMINAL, samples);
        assert_eq!(bringup.states(), [Fault, WaitPg, Off]);
        bringup.step(999, true, NOMINAL, samples);
        assert_eq!(bringup.states(), [Fault, Fault, Off]);
    }
}
