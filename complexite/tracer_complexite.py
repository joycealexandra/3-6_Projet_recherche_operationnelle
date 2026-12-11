import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

# Lecture des données expérimentales
df = pd.read_csv("complexite.csv")

# Calcul STRICT du MAXIMUM (pire des cas) pour chaque taille n
pire_cas = df.groupby("n").agg(
    theta_no_max=("theta_no_s", "max"),
    theta_bh_max=("theta_bh_s", "max"),
    t_no_max=("t_no_s", "max"),
    t_bh_max=("t_bh_s", "max"),
    total_no_max=("total_no_s", "max"),
    total_bh_max=("total_bh_s", "max"),
    rapport_max=("rapport_no_bh", "max"),
).reset_index()

def exposant_pire_cas(n_vals, max_vals):
    # Filtre les éventuels zéros de chronométrage sur n=10 avant le log
    masque = max_vals > 0
    pente, _ = np.polyfit(np.log(n_vals[masque]), np.log(max_vals[masque]), 1)
    return pente

k_theta_no = exposant_pire_cas(pire_cas["n"], pire_cas["theta_no_max"])
k_theta_bh = exposant_pire_cas(pire_cas["n"], pire_cas["theta_bh_max"])
k_t_no     = exposant_pire_cas(pire_cas["n"], pire_cas["t_no_max"])
k_t_bh     = exposant_pire_cas(pire_cas["n"], pire_cas["t_bh_max"])
k_tot_no   = exposant_pire_cas(pire_cas["n"], pire_cas["total_no_max"])
k_tot_bh   = exposant_pire_cas(pire_cas["n"], pire_cas["total_bh_max"])

# =========================================================================
# 1 & 2. Nuages de points + MAXIMUM : Initialisation θ_NO(n) et θ_BH(n)
# =========================================================================
fig, axes = plt.subplots(1, 2, figsize=(13, 5))

axes[0].scatter(df["n"], df["theta_no_s"], alpha=0.35, color="#1f77b4", label="Essais individuels")
axes[0].plot(pire_cas["n"], pire_cas["theta_no_max"], "-o", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_theta_no:.2f}))")
axes[0].set_title("1. Initialisation Nord-Ouest : θ_NO(n)")
axes[0].set_xlabel("Taille n")
axes[0].set_ylabel("Temps θ_NO(n) (s)")
axes[0].legend()
axes[0].grid(True, linestyle="--", alpha=0.5)

axes[1].scatter(df["n"], df["theta_bh_s"], alpha=0.35, color="#ff7f0e", label="Essais individuels")
axes[1].plot(pire_cas["n"], pire_cas["theta_bh_max"], "-s", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_theta_bh:.2f}))")
axes[1].set_title("2. Initialisation Balas-Hammer : θ_BH(n)")
axes[1].set_xlabel("Taille n")
axes[1].set_ylabel("Temps θ_BH(n) (s)")
axes[1].legend()
axes[1].grid(True, linestyle="--", alpha=0.5)

plt.tight_layout()
plt.savefig("1_2_nuages_max_initialisation.png", dpi=150)

# =========================================================================
# 3 & 4. Nuages de points + MAXIMUM : Marche-pied t_NO(n) et t_BH(n)
# =========================================================================
fig, axes = plt.subplots(1, 2, figsize=(13, 5))

axes[0].scatter(df["n"], df["t_no_s"], alpha=0.35, color="#1f77b4", label="Essais individuels")
axes[0].plot(pire_cas["n"], pire_cas["t_no_max"], "-o", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_t_no:.2f}))")
axes[0].set_title("3. Marche-pied post-Nord-Ouest : t_NO(n)")
axes[0].set_xlabel("Taille n")
axes[0].set_ylabel("Temps t_NO(n) (s)")
axes[0].legend()
axes[0].grid(True, linestyle="--", alpha=0.5)

axes[1].scatter(df["n"], df["t_bh_s"], alpha=0.35, color="#2ca02c", label="Essais individuels")
axes[1].plot(pire_cas["n"], pire_cas["t_bh_max"], "-s", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_t_bh:.2f}))")
axes[1].set_title("4. Marche-pied post-Balas-Hammer : t_BH(n)")
axes[1].set_xlabel("Taille n")
axes[1].set_ylabel("Temps t_BH(n) (s)")
axes[1].legend()
axes[1].grid(True, linestyle="--", alpha=0.5)

plt.tight_layout()
plt.savefig("3_4_nuages_max_marche_pied.png", dpi=150)

# =========================================================================
# 5 & 6. Nuages de points + MAXIMUM : Temps totaux (θ + t)
# =========================================================================
fig, axes = plt.subplots(1, 2, figsize=(13, 5))

axes[0].scatter(df["n"], df["total_no_s"], alpha=0.35, color="#1f77b4", label="Essais individuels")
axes[0].plot(pire_cas["n"], pire_cas["total_no_max"], "-o", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_tot_no:.2f}))")
axes[0].set_title("5. Temps total Nord-Ouest : θ_NO(n) + t_NO(n)")
axes[0].set_xlabel("Taille n")
axes[0].set_ylabel("Temps total (s)")
axes[0].legend()
axes[0].grid(True, linestyle="--", alpha=0.5)

axes[1].scatter(df["n"], df["total_bh_s"], alpha=0.35, color="#2ca02c", label="Essais individuels")
axes[1].plot(pire_cas["n"], pire_cas["total_bh_max"], "-s", color="#d62728", linewidth=2,
             label=f"Maximum (pire cas ≈ O(n^{k_tot_bh:.2f}))")
axes[1].set_title("6. Temps total Balas-Hammer : θ_BH(n) + t_BH(n)")
axes[1].set_xlabel("Taille n")
axes[1].set_ylabel("Temps total (s)")
axes[1].legend()
axes[1].grid(True, linestyle="--", alpha=0.5)

plt.tight_layout()
plt.savefig("5_6_nuages_max_totaux.png", dpi=150)

# =========================================================================
# 7. Rapport (t_NO + θ_NO) / (t_BH + θ_BH) : Nuage + MAXIMUM pour chaque n
# =========================================================================
plt.figure(figsize=(9, 5))
plt.scatter(df["n"], df["rapport_no_bh"], alpha=0.35, color="#9467bd", label="Essais individuels")
plt.plot(pire_cas["n"], pire_cas["rapport_max"], "-o", color="#d62728", linewidth=2,
         label="Maximum du rapport par taille n")
plt.axhline(1.0, color="black", linestyle="--", linewidth=1.2, label="Égalité (rapport = 1)")
plt.title("7. Rapport des temps totaux (θ_NO + t_NO) / (θ_BH + t_BH) — Nuage et Maximum")
plt.xlabel("Taille n")
plt.ylabel("Rapport")
plt.legend()
plt.grid(True, linestyle="--", alpha=0.5)
plt.tight_layout()
plt.savefig("7_rapport_nuage_max.png", dpi=150)

print("=== SYNTHESE PIRE DES CAS (MAXIMUM PAR TAILLE n) ===")
print(pire_cas.to_string(index=False))
print(f"\nExposants expérimentaux (pire cas O(n^k)) :")
print(f"  theta_NO : O(n^{k_theta_no:.2f}) | theta_BH : O(n^{k_theta_bh:.2f})")
print(f"  t_NO     : O(n^{k_t_no:.2f}) | t_BH     : O(n^{k_t_bh:.2f})")
print(f"  total_NO : O(n^{k_tot_no:.2f}) | total_BH : O(n^{k_tot_bh:.2f})")