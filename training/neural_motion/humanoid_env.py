"""
LAEEB Engine — Milestone 3: Shared Neural Motion RL Environment
Matches the exact 13-joint humanoid skeleton, PD joint controller,
morphology parameters, and DeepMimic reward structure in C++.
"""

import math
from dataclasses import dataclass
import numpy as np


NUM_JOINTS = 13
DOF_PER_JOINT = 3
ACTION_DIM = NUM_JOINTS * DOF_PER_JOINT  # 39 target joint angles (radians)

# Observation vector layout (91 floats):
#   root_height (1) + root_rot (3) + root_vel (3)
#   + joint_angles (39) + joint_vels (39)
#   + phase_sin_cos (2) + body_proportions (4: height, leg, arm, mass_norm)
OBS_DIM = 1 + 3 + 3 + ACTION_DIM + ACTION_DIM + 2 + 4


@dataclass
class MorphologyParams:
    height_scale: float = 1.0
    leg_scale: float = 1.0
    arm_scale: float = 1.0
    mass_kg: float = 72.0


def sample_reference_walk(phase: float) -> np.ndarray:
    """Biomechanical reference walk pose matching MotionClip::CreateWalkClip()."""
    s = math.sin(phase)
    c = math.cos(phase)
    l_swing = max(0.0, -c)
    r_swing = max(0.0, c)

    pose = np.zeros((NUM_JOINTS, 3), dtype=np.float32)
    pose[0] = [0.03, s * 0.08, -s * 0.03]                      # Pelvis
    pose[1] = [0.06, -s * 0.14, s * 0.04]                      # Torso
    pose[2] = [-0.04, s * 0.06, 0.0]                           # Head
    pose[3] = [-s * 0.45, 0.0, 0.10]                           # L UpperArm
    pose[4] = [-0.35 - max(0.0, -s) * 0.35, 0.0, 0.0]          # L Forearm
    pose[5] = [s * 0.45, 0.0, -0.10]                           # R UpperArm
    pose[6] = [-0.35 - max(0.0, s) * 0.35, 0.0, 0.0]           # R Forearm
    pose[7] = [s * 0.52, 0.0, 0.0]                             # L Thigh
    pose[8] = [0.12 + l_swing * 0.92, 0.0, 0.0]                # L Shin
    pose[9] = [-s * 0.22, 0.0, 0.0]                            # L Foot
    pose[10] = [-s * 0.52, 0.0, 0.0]                           # R Thigh
    pose[11] = [0.12 + r_swing * 0.92, 0.0, 0.0]               # R Shin
    pose[12] = [s * 0.22, 0.0, 0.0]                            # R Foot
    return pose.reshape(-1)


class LAEEBHumanoidEnv:
    """Lightweight vectorized-ready RL tracking environment for shared morphology training."""

    def __init__(self, dt: float = 1.0 / 60.0, randomize_morphology: bool = True):
        self.dt = dt
        self.randomize_morphology = randomize_morphology
        self.kp = 140.0
        self.kd = 16.0
        self.cycle_seconds = 1.05
        self.max_steps = 600
        self.reset()

    def reset(self) -> np.ndarray:
        if self.randomize_morphology:
            self.morph = MorphologyParams(
                height_scale=float(np.random.uniform(0.80, 1.25)),
                leg_scale=float(np.random.uniform(0.85, 1.20)),
                arm_scale=float(np.random.uniform(0.85, 1.20)),
                mass_kg=float(np.random.uniform(55.0, 105.0)),
            )
        else:
            self.morph = MorphologyParams()

        self.step_count = 0
        self.phase = float(np.random.uniform(0.0, 2.0 * math.pi))
        self.root_y = 0.96 * self.morph.height_scale
        self.root_rot = np.zeros(3, dtype=np.float32)
        self.root_vel = np.array([0.0, 0.0, 1.45], dtype=np.float32)
        self.angles = sample_reference_walk(self.phase).copy()
        self.ang_vel = np.zeros(ACTION_DIM, dtype=np.float32)
        return self._get_obs()

    def _get_obs(self) -> np.ndarray:
        return np.concatenate([
            np.array([self.root_y], dtype=np.float32),
            self.root_rot,
            self.root_vel,
            self.angles,
            self.ang_vel,
            np.array([math.sin(self.phase), math.cos(self.phase)], dtype=np.float32),
            np.array([
                self.morph.height_scale,
                self.morph.leg_scale,
                self.morph.arm_scale,
                self.morph.mass_kg / 72.0,
            ], dtype=np.float32),
        ]).astype(np.float32)

    def step(self, action: np.ndarray):
        self.step_count += 1
        target_angles = np.clip(action, -2.3, 2.3).astype(np.float32)

        # PD Controller: tau = kp * (theta_target - theta) - kd * theta_dot
        inertia = 0.22 * (self.morph.mass_kg / 72.0) * (self.morph.height_scale ** 2)
        tau = np.clip(self.kp * (target_angles - self.angles) - self.kd * self.ang_vel, -180.0, 180.0)
        self.ang_vel = (self.ang_vel + (tau / inertia) * self.dt) * math.exp(-1.5 * self.dt)
        self.angles = np.clip(self.angles + self.ang_vel * self.dt, -2.3, 2.3)

        # Occasional small random push disturbance for robustness
        if np.random.rand() < 0.015:
            push = np.random.uniform(-0.25, 0.25, size=3).astype(np.float32)
            self.root_rot += push * 0.25
        self.root_rot *= math.exp(-5.0 * self.dt)

        # Advance reference phase
        self.phase = (self.phase + (2.0 * math.pi / self.cycle_seconds) * self.dt) % (2.0 * math.pi)
        ref_pose = sample_reference_walk(self.phase)

        # DeepMimic weighted reward:
        # R = w_imitation*R_imitation + w_task*R_task + w_alive*R_alive + w_energy*R_energy
        pose_err = float(np.sum((ref_pose - self.angles) ** 2))
        r_imitation = math.exp(-2.0 * pose_err)
        r_task = math.exp(-1.5 * float(np.sum((self.root_vel - np.array([0.0, 0.0, 1.45])) ** 2)))
        r_alive = max(0.0, math.cos(float(self.root_rot[0])) * math.cos(float(self.root_rot[2])))
        r_energy = -0.00002 * float(np.sum(tau ** 2))

        reward = 0.55 * r_imitation + 0.25 * r_task + 0.20 * r_alive + r_energy
        done = (self.step_count >= self.max_steps) or (r_alive < 0.35)

        return self._get_obs(), float(reward), done, {
            "r_imitation": r_imitation,
            "r_task": r_task,
            "r_alive": r_alive,
            "r_energy": r_energy,
        }
