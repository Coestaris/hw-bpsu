#![cfg_attr(target_os = "none", no_std)]
#![cfg_attr(target_os = "none", no_main)]

#[cfg(all(target_arch = "arm", target_os = "none"))]
mod bsp;

#[cfg(any(test, target_os = "none"))]
mod bringup;
#[cfg(target_os = "none")]
mod drivers;
