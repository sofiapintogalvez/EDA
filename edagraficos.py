import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv('/rptas10.csv', header=None, names=['distancia'])

plt.figure(figsize=(8, 6))
plt.hist(df['distancia'], bins=12, color='#4c6a80', edgecolor='white')
plt.title('Distancia entre puntos con dimensión 10')
plt.xlabel('Distancia')
plt.ylabel('Frecuencia')
plt.grid(True, alpha=0.5)
plt.xlim(left=0)
plt.ylim(bottom=0)
plt.show()