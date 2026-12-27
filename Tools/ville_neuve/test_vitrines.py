"""Contrôles TM7 hors moteur. Depuis la racine, python -B Tools/ville_neuve/test_vitrines.py"""
import math
import unittest

from ambiance_vitrines import cafes
from implantation_vitrines import decalage, reserves, vitrines


def kit(travees):
    vitres = []
    for t in travees:
        x,y = decalage(t,27.4*t[4],-15.6)
        vitres.append([x,y,t[2]+60.4,t[3],2.452*t[4],1,2.442])
    return {'RDC_Vitrine':travees, 'Vitre':vitres}


def presents(pieces, lieux=()):
    return [t for lot in vitrines(pieces,lieux).values() for t in lot]


class Implantation(unittest.TestCase):
    def test_alignment(self):
        for a in range(-180,181,15):
            for largeur in (.875,1,1.25):
                p = kit([[13,27,240,a,largeur,1,1]])
                pose, = presents(p)
                self.assertLess(math.dist(pose[:2],decalage(p['Vitre'][0],0,-3.3)),1e-6)
                self.assertAlmostEqual(pose[4],largeur)
                self.assertAlmostEqual(pose[2],300.7)
                self.assertEqual(pose[3],a)
                self.assertEqual(pose[5],.064)  # 27/12 : partout la même profondeur

    def test_passage_etroit(self):
        t, = presents(kit([[0,-50,0,180,1,1,1]]))
        self.assertLess(18.9 + t[5]*55.75,23)
        self.assertGreater(18.9 + t[5]*55.75,21)

    def test_lieux(self):
        p = kit([[0,0,0,0,1,1,1],[1900,0,0,0,1,1,1]])
        zones = reserves([dict(x_m=1.5,y_m=0,longueur_m=12,largeur_m=9)])
        t, = presents(p,zones)
        self.assertGreater(t[0],1900)

    def test_verre_incompatible(self):
        for champ in (0,1,2,3,4,6):
            p = kit([[75,135,0,55,1,1,1]])
            p['Vitre'][0][champ] += 1
            with self.assertRaises(ValueError):
                presents(p)

    def test_variation_reproductible(self):
        travees = [[i*300,0,0,0,1,1,1] for i in range(25)]
        lots = vitrines(kit(travees),[])
        self.assertEqual(lots,vitrines(kit(travees[::-1]),[]))
        for lot in lots.values():
            self.assertTrue(all(b[0]-a[0]>=740 for a,b in zip(lot,lot[1:])))

    def test_cafes(self):
        ts = [[i*300,0,60.7,0,1,1,1] for i in range(100)]
        points = cafes(ts)
        self.assertEqual(len(points),4)
        self.assertEqual(points[0],(122.6,19,0,0))
        self.assertTrue(all(b[0]-a[0]>=9000 for a,b in zip(points,points[1:])))


if __name__ == '__main__':
    unittest.main()
