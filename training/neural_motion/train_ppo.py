"""
LAEEB Engine — Milestone 3: Shared Neural Motion Policy Trainer & ONNX Exporter
Trains a compact morphology-conditioned MLP policy to track reference locomotion
across randomized humanoid body proportions, then exports to ONNX for C++ inference.

Usage:
    pip install -r requirements.txt
    python train_ppo.py --epochs 150 --export ../../assets/models/shared_motion_policy.onnx
"""

import argparse
from pathlib import Path
import numpy as np
import torch
import torch.nn as nn
import torch.optim as optim

from humanoid_env import LAEEBHumanoidEnv, OBS_DIM, ACTION_DIM


class SharedMotionPolicy(nn.Module):
    """Compact 3-layer MLP policy suitable for <0.2ms real-time ONNX inference in LAEEB Engine."""

    def __init__(self, obs_dim: int = OBS_DIM, action_dim: int = ACTION_DIM):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(obs_dim, 256),
            nn.ELU(),
            nn.Linear(256, 256),
            nn.ELU(),
            nn.Linear(256, action_dim),
            nn.Tanh(),
        )
        self.action_scale = 2.2

    def forward(self, obs: torch.Tensor) -> torch.Tensor:
        return self.net(obs) * self.action_scale


class ValueNetwork(nn.Module):
    def __init__(self, obs_dim: int = OBS_DIM):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(obs_dim, 256),
            nn.ELU(),
            nn.Linear(256, 128),
            nn.ELU(),
            nn.Linear(128, 1),
        )

    def forward(self, obs: torch.Tensor) -> torch.Tensor:
        return self.net(obs).squeeze(-1)


def export_to_laeeb_bin(policy: SharedMotionPolicy, output_path: Path):
    """Exports compact float32 MLP weights ('LMLP') for zero-dependency C++ inference in LAEEB Engine."""
    import struct
    output_path.parent.mkdir(parents=True, exist_ok=True)
    linear_layers = [m for m in policy.net if isinstance(m, nn.Linear)]
    with open(output_path, "wb") as f:
        f.write(b"LMLP")
        f.write(struct.pack("<If", len(linear_layers), float(policy.action_scale)))
        for layer in linear_layers:
            w = layer.weight.detach().cpu().numpy().astype(np.float32)
            b = layer.bias.detach().cpu().numpy().astype(np.float32)
            f.write(struct.pack("<II", w.shape[1], w.shape[0]))
            f.write(w.tobytes())
            f.write(b.tobytes())
    print(f"[LAEEB] Exported native C++ policy weights -> {output_path}")


def export_to_onnx(policy: SharedMotionPolicy, output_path: Path):
    output_path.parent.mkdir(parents=True, exist_ok=True)
    policy.eval()
    dummy_obs = torch.zeros(1, OBS_DIM, dtype=torch.float32)
    torch.onnx.export(
        policy,
        dummy_obs,
        str(output_path),
        input_names=["observation"],
        output_names=["target_joint_angles"],
        dynamic_axes={"observation": {0: "batch"}, "target_joint_angles": {0: "batch"}},
        opset_version=17,
    )
    print(f"[LAEEB] Exported ONNX shared motion policy -> {output_path}")
    export_to_laeeb_bin(policy, output_path.with_suffix(".bin"))


def train(epochs: int, rollout_steps: int, lr: float, export_path: Path):
    env = LAEEBHumanoidEnv(randomize_morphology=True)
    policy = SharedMotionPolicy()
    value_net = ValueNetwork()
    log_std = nn.Parameter(torch.full((ACTION_DIM,), -1.6))

    optimizer = optim.Adam(
        list(policy.parameters()) + list(value_net.parameters()) + [log_std],
        lr=lr,
    )

    gamma = 0.99
    lam = 0.95
    clip_eps = 0.2

    for epoch in range(1, epochs + 1):
        obs_buf, act_buf, logp_buf, rew_buf, val_buf, done_buf = [], [], [], [], [], []
        obs = env.reset()

        for _ in range(rollout_steps):
            obs_t = torch.from_numpy(obs).unsqueeze(0)
            with torch.no_grad():
                mean = policy(obs_t)
                std = torch.exp(log_std).clamp(0.03, 0.6)
                dist = torch.distributions.Normal(mean, std)
                act = dist.sample()
                logp = dist.log_prob(act).sum(-1)
                val = value_net(obs_t)

            next_obs, rew, done, _ = env.step(act.squeeze(0).numpy())
            obs_buf.append(obs)
            act_buf.append(act.squeeze(0).numpy())
            logp_buf.append(logp.item())
            rew_buf.append(rew)
            val_buf.append(val.item())
            done_buf.append(float(done))
            obs = env.reset() if done else next_obs

        # Generalized Advantage Estimation (GAE)
        adv = np.zeros(rollout_steps, dtype=np.float32)
        last_gae = 0.0
        for t in reversed(range(rollout_steps)):
            next_val = 0.0 if t == rollout_steps - 1 else val_buf[t + 1]
            non_terminal = 1.0 - done_buf[t]
            delta = rew_buf[t] + gamma * next_val * non_terminal - val_buf[t]
            last_gae = delta + gamma * lam * non_terminal * last_gae
            adv[t] = last_gae

        returns = adv + np.array(val_buf, dtype=np.float32)
        adv = (adv - adv.mean()) / (adv.std() + 1e-8)

        obs_tensor = torch.from_numpy(np.array(obs_buf, dtype=np.float32))
        act_tensor = torch.from_numpy(np.array(act_buf, dtype=np.float32))
        old_logp_t = torch.from_numpy(np.array(logp_buf, dtype=np.float32))
        adv_tensor = torch.from_numpy(adv)
        ret_tensor = torch.from_numpy(returns)

        for _ in range(4):
            mean = policy(obs_tensor)
            std = torch.exp(log_std).clamp(0.03, 0.6)
            dist = torch.distributions.Normal(mean, std)
            new_logp = dist.log_prob(act_tensor).sum(-1)
            ratio = torch.exp(new_logp - old_logp_t)
            surr1 = ratio * adv_tensor
            surr2 = torch.clamp(ratio, 1.0 - clip_eps, 1.0 + clip_eps) * adv_tensor
            policy_loss = -torch.min(surr1, surr2).mean()
            value_loss = 0.5 * ((value_net(obs_tensor) - ret_tensor) ** 2).mean()
            loss = policy_loss + 0.5 * value_loss

            optimizer.zero_grad()
            loss.backward()
            nn.utils.clip_grad_norm_(policy.parameters(), 0.5)
            optimizer.step()

        if epoch % 10 == 0 or epoch == 1:
            print(f"[Epoch {epoch:03d}/{epochs}] Mean Step Reward: {np.mean(rew_buf):.4f}")

    export_to_onnx(policy, export_path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--epochs", type=int, default=150)
    parser.add_argument("--steps", type=int, default=1024)
    parser.add_argument("--lr", type=float, default=3e-4)
    parser.add_argument("--export", type=str, default="../../assets/models/shared_motion_policy.onnx")
    args = parser.parse_args()
    train(args.epochs, args.steps, args.lr, Path(args.export))
