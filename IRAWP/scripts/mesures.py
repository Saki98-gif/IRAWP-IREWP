"""Energie consommee (J, moyenne par noeud) et echauffement (degC, moyenne et maximum) a la fin d'une simulation."""
import statistics as st
def lire(fichier, exclus=()):
    T, E = {}, {}
    for line in open(fichier):
        _, k, n, v = line.split()
        if int(n) not in exclus: (T if k == 'T' else E)[int(n)] = float(v)
    return st.mean(E.values()), st.mean(T.values()), max(T.values())
