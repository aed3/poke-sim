require('fs').existsSync(__dirname + '/../pokemon-showdown') ||
  (console.error('Add the Pokemon Showdown library to the `tools` folder.'), process.exit(1));

const formats = [
  {game: 'Red, Blue, & Yellow', name: 'gen1'},
  {game: 'Gold, Silver, & Crystal', name: 'gen2'},
  {game: 'Ruby, Sapphire, & Emerald', name: 'gen3'},
  {game: 'Diamond, Pearl, & Platinum', name: 'gen4pt'},
  {game: 'Heart Gold & Soul Silver', name: 'gen4'},
  {game: 'Black & White', name: 'gen5bw1'},
  {game: 'Black 2 & White 2', name: 'gen5'},
  {game: 'X & Y', name: 'gen6xy'},
  {game: 'Omega Ruby & Alpha Sapphire', name: 'gen6'},
  {game: 'Sun & Moon', name: 'gen7sm'},
  {game: 'Ultra Sun & Ultra Moon', name: 'gen7'},
  {game: 'Let\'s Go Pikachu & Eevee', name: 'gen7letsgo'},
  {game: 'Sword & Shield', name: 'gen8'},
  {game: 'Brilliant Diamond & Shining Pearl', name: 'gen8bdsp'},
  {game: 'Scarlet & Violet', name: 'gen9'},
  {game: 'Champions', name: 'champions'},
];

/** @param {String} name **/
const toAllCaps = name =>
  name.replaceAll('\'', '').replaceAll('é', 'e').toUpperCase().replace(/[^A-Z0-9]+/g, '_').replace(/_$/g, '');

const directChanges = {
  'Pikachu-Cosplay': 'Cosplay Pikachu',
  'Pikachu-PhD': 'Pikachu, Ph.D.',
  'Nidoran-F': 'Nidoran Female',
  'Nidoran-M': 'Nidoran Male',
  'Darmanitan-Zen': 'Zen Mode Darmanitan',
  'Darmanitan-Galar-Zen': 'Galarian Zen Mode Darmanitan',
  'Greninja-Ash': 'Ash-Greninja',
  'Greninja-Bond': 'Battle Bond Greninja',
  'Floette-Eternal': 'Eternal Flower Floette',
  'Furfrou-Natural': 'Natural Furfrou',
  'Minior': 'Core Minior',
  'Minior-Meteor': 'Meteor Minior',
  'Mimikyu-Busted-Totem': 'Busted Totem Mimikyu',
  'Kommo-o-Totem': 'Totem Kommo-o',
  'Magearna-Original': 'Original Color Magearna',
  'Magearna-Original-Mega': 'Mega Original Color Magearna',
  'Toxtricity-Gmax': 'Gigantamax Amped Toxtricity',
  'Toxtricity-Low-Key-Gmax': 'Gigantamax Low-Key Toxtricity',
  'Eiscue-Ice': 'Ice Face Eiscue',
  'Eiscue-Noice': 'Noice Face Eiscue',
  'Morpeko-Full-Belly': 'Full Belly Mode Morpeko',
  'Morpeko-Hangry': 'Hangry Mode Morpeko',
  'Zacian-Crowned': 'Crowned Sword Zacian',
  'Zamazenta-Crowned': 'Crowned Shield Zamazenta',
  'Urshifu-Gmax': 'Gigantamax Single Strike Style Urshifu',
  'Urshifu-Rapid-Strike-Gmax': 'Gigantamax Rapid Strike Style Urshifu',
};

/**
 * @param {String} name
 * @param {String} [formName]
 * @returns {String}
 **/
const convertShowdownName = (name, formName) => {
  if (name === 'Arceus') return name;

  if (formName) {
    name += '-' + formName;
  }

  if (directChanges[name]) {
    return directChanges[name];
  }
  name = name.replaceAll('’', '\'');

  const fixes = [
    {
      regex:
        /^([^-]*)-(Mega|Starter|Spiky-eared|Primal|Heat|Wash|Frost|Fan|Mow|Ash|Dusk-Mane|Dawn-Wings|Ultra|Eternamax|Dada|Bloodmoon)$/,
      template: '_2 _1',
    },
    {regex: /^Unown-(.*)$/, template: 'Unown _1'},
    {regex: /^Basculin-(.*)$/, template: '_1 Basculin'},
    {regex: /^(Gourgeist|Pumpkaboo)-([^-]*)$/, template: '_2 Size _1'},
    {regex: /^(Zacian|Zamazenta)-Hero$/, template: 'Hero of Many Battles _1'},
    {regex: /^Genesect-(.*)$/, template: '_1 Drive Genesect'},
    {regex: /^(Wormadam|Burmy)-([^-]*)$/, template: '_2 Cloak _1'},
    {regex: /^(Gastrodon|Shellos)-([^-]*)$/, template: '_2 Sea _1'},
    {regex: /^Oricorio-(.*)$/, template: '_1 Style Oricorio'},
    {regex: /^Calyrex-(.*)$/, template: '_1 Rider Calyrex'},
    {regex: /^Maushold-([^-]*)$/, template: 'Family of _1 Maushold'},
    {regex: /^Squawkabilly-([^-]*)$/, template: '_1 Plumage Squawkabilly'},
    {regex: /^Vivillon-([^-]*)$/, template: '_1 Pattern Vivillon'},
    {regex: /^Furfrou-([^-]*)$/, template: '_1 Trim Furfrou'},
    {regex: /^Minior-([^-]*)$/, template: '_1 Core Minior'},
    {regex: /^Zygarde-([^-]*)$/, template: 'Zygarde _1'},
    {regex: /^Alcremie-([^-]*)(-| )([^-]*)$/, template: '_1 _3 Alcremie'},
    {regex: /^Ogerpon-([^-]*)$/, template: '_1 Mask Ogerpon'},
    {regex: /^Ogerpon-([^-]*)-Tera$/, template: 'Tera _1 Mask Ogerpon'},
    {regex: /^Urshifu-([^-]*)-([^-]*)$/, template: '_1 _2 Style Urshifu'},
    {regex: /^Tatsugiri-(.*)-Mega$/, template: 'Mega _1 Tatsugiri'},
    {regex: /^Dudunsparce-(.*)$/, template: '_1 Dudunsparce'},
    {regex: /^(Flabébé|Floette|Florges)-([^-]*)$/, template: '_2 Flower _1'},
    {regex: /^(Arceus|Silvally)-([^-]*)$/, template: '_1 _2'},
    {regex: /^([^-]*)-Mega-(X|Y|Z)$/, template: 'Mega _1 _2'},
    {regex: /^([^-]*)-(Confined|Unbound)$/, template: '_1 _2'},
    {regex: /^([^-]*)-(Black|White)$/, template: '_2 _1'},
    {regex: /^Pikachu-(Original|Hoenn|Sinnoh|Unova|Kalos|Alola|Partner|World)$/, template: '_1 Cap Pikachu'},
    {regex: /^([^-]*)-Alola$/, template: 'Alolan _1'},
    {regex: /^([^-]*)-Alola-Totem$/, template: 'Totem Alolan _1'},
    {regex: /^([^-]*)-Totem$/, template: 'Totem _1'},
    {regex: /^([^-]*)-Galar$/, template: 'Galarian _1'},
    {regex: /^([^-]*)-Gmax$/, template: 'Gigantamax _1'},
    {regex: /^([^-]*)-Hisui$/, template: 'Hisuian _1'},
    {regex: /^([^-]*)-Paldea$/, template: 'Paldean _1'},
    {regex: /^Tauros-Paldea-([^-]*)$/, template: '_1 Bread Paldean Tauros'},
    {regex: /^([^-]*)-F$/, template: 'Female _1'},
    {regex: /^([^-]*)-M$/, template: 'Male _1'},
    {regex: /^Pikachu-(Rock-Star|Belle|Pop-Star|Libre)$/, template: 'Pikachu _1'},
    {regex: /^Pikachu-([^-]*)$/, template: '_1 Pikachu'},
    {regex: /^([^-]*)-(Z|o|Oh|Lu|Pao|Chien|Yu)$/, template: '_1-_2'},
    {regex: /^([^-]*)-(.*)$/, template: '_2 _1'},
  ];

  for (const fix of fixes) {
    const matches = fix.regex.exec(name);
    if (matches) {
      let newName = fix.template;
      for (let i = 1; i < matches.length; i++) {
        newName = newName.replace('_' + i, matches[i]);
      }
      return newName;
    }
  }

  return name;
};

module.exports = {
  formats,
  toAllCaps,
  convertShowdownName,
};
