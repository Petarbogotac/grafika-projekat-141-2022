# Scena garaze

141/2022 - Petar Deljanin

Projetak predstavlja jednostavn 3D model garaze sa enterierom

## Controls

E -> Pali se i gasi svetlo

R -> Auto se rotira oko svoje ose

## Features

### Fundamental:

[ ] Imamo dva tipa osnovnog osvetljenja point light kao glavni izvor
svetlosti(lampa), i ambientalno osvetljenje da ne bi sve bilo crno kada se lampa ugasi
[ ] Pressing E I --- pocinje treperenje svetla --- AFTER 1 SECOND
--- svetlo se stabilizuje i ostaje upaljeno
[ ] Pressing E II --- svetlo se gasi
[ ] Pressing R --- AFTER 2 SECONDS --- auto pocinje da se rotira
--- AFTER 3.0 SECONDS --- auto se vraca u pocetni
polozaj

### Group A:

[ ] Frame-buffers with post-processing   
[ ] Off-screen Anti-Aliasing  
[ ] Parallax Mapping
[ ] Bloom with the use of HDR

### Group B:

[ ] Deferred Shading  
[ ] Point Shadows  
[ ] SSAO

### Engine improvement:

[ ]

## Models:

Nisam koristio vec postojece modele, svi modeli
su napravljeni rucno od prostih geometrijskih tela

## Textures

Tekstura poda: https://ambientcg.com/view?id=Concrete008  
Tekstura zidova: https://ambientcg.com/view?id=Concrete030  
Tekstura garaznih vrata: https://ambientcg.com/view?id=CorrugatedSteel009

{OTHER-RESOURCES}
