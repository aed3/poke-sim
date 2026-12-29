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
  'Pikachu-Cosplay': {name: 'Cosplay Pikachu'},
  'Pikachu-PhD': {name: 'Pikachu, Ph.D.'},
  'Nidoran-F': {name: 'Nidoran Female'},
  'Nidoran-M': {name: 'Nidoran Male'},
  'Darmanitan-Standard': {name: 'Standard Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Zen': {name: 'Zen Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Galar': {name: 'Galarian Standard Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Galar-Zen': {name: 'Galarian Zen Mode Darmanitan', specifier: 'Mode'},
  'Greninja-Ash': {name: 'Ash-Greninja'},
  'Vivillon-Pokeball': {name: 'Poké Ball Pattern Vivillon', specifier: 'Pattern'},
  'Greninja-Bond': {name: 'Battle Bond Greninja'},
  'Floette-Eternal': {name: 'Eternal Flower Floette', specifier: 'Flower'},
  'Furfrou-Natural': {name: 'Natural Form Furfrou', specifier: 'Form'},
  'Minior': {name: 'Core Form Minior', specifier: 'Form'},
  'Minior-Meteor': {name: 'Meteor Form Minior', specifier: 'Form'},
  'Mimikyu-Busted-Totem': {name: 'Busted Totem Mimikyu'},
  'Kommo-o-Totem': {name: 'Totem Kommo-o'},
  'Magearna-Original': {name: 'Original Color Magearna', specifier: 'Color'},
  'Magearna-Original-Mega': {name: 'Original Color Mega Magearna', specifier: 'Color'},
  'Toxtricity-Low-Key': {name: 'Low Key Form Toxtricity', specifier: 'Form'},
  'Toxtricity-Gmax': {name: 'Amped Form Gigantamax Toxtricity', specifier: 'Form'},
  'Toxtricity-Low-Key-Gmax': {name: 'Low Key Form Gigantamax Toxtricity', specifier: 'Form'},
  'Eiscue-Ice': {name: 'Ice Face Eiscue', specifier: 'Face'},
  'Eiscue-Noice': {name: 'Noice Face Eiscue', specifier: 'Face'},
  'Morpeko-Full-Belly': {name: 'Full Belly Mode Morpeko', specifier: 'Mode'},
  'Morpeko-Hangry': {name: 'Hangry Mode Morpeko', specifier: 'Mode'},
  'Zacian-Crowned': {name: 'Crowned Sword Zacian'},
  'Zamazenta-Crowned': {name: 'Crowned Shield Zamazenta'},
  'Urshifu-Gmax': {name: 'Single Strike Style Gigantamax Urshifu', specifier: 'Strike Style'},
  'Urshifu-Rapid-Strike-Gmax': {name: 'Rapid Strike Style Gigantamax Urshifu', specifier: 'Strike Style'},
};

/**
 * @param {String} name
 * @param {String} [formName]
 * @returns {{name: String; specifier?: String}}
 **/
const convertSpeciesName = (name, formName) => {
  if (name === 'Arceus') return {name};

  if (formName) {
    name += '-' + formName;
  }

  if (directChanges[name]) {
    return directChanges[name];
  }
  name = name.replaceAll('’', '\'');

  const fixes = [
    {
      regex: /^([^-]*)-(Mega|Starter|Spiky-eared|Primal|Heat|Wash|Frost|Fan|Mow|Ash|Ultra|Eternamax|Dada|Bloodmoon)$/,
      template: '$2 $1',
    },
    {regex: /^Unown-(.*)$/, template: 'Unown $1'},
    {regex: /^(Wormadam|Burmy)-([^-]*)$/, template: '$2 Cloak $1', specifier: 'Cloak'},
    {regex: /^(Gastrodon|Shellos)-([^-]*)$/, template: '$2 Sea $1', specifier: 'Sea'},
    {regex: /^Arceus-([^-]*)$/, template: 'Arceus $1'},
    {regex: /^Basculin-(.*)$/, template: '$1 Form Basculin', specifier: 'Striped Form'},
    {regex: /^Genesect-(.*)$/, template: '$1 Drive Genesect', specifier: 'Drive'},
    {regex: /^Vivillon-([^-]*)$/, template: '$1 Pattern Vivillon', specifier: 'Pattern'},
    {regex: /^(Flabébé|Floette|Florges)-([^-]*)$/, template: '$2 Flower $1', specifier: 'Flower'},
    {regex: /^Furfrou-([^-]*)$/, template: '$1 Trim Furfrou', specifier: 'Trim'},
    {regex: /^(Gourgeist|Pumpkaboo)-Average$/, template: 'Medium Variety $1', specifier: 'Variety'},
    {regex: /^(Gourgeist|Pumpkaboo)-Super$/, template: 'Jumbo Variety $1', specifier: 'Variety'},
    {regex: /^(Gourgeist|Pumpkaboo)-([^-]*)$/, template: '$2 Variety $1', specifier: 'Variety'},
    {regex: /^Xerneas-([^-]*)$/, template: '$1 Mode Xerneas', specifier: 'Mode'},
    {regex: /^Oricorio-(.*)$/, template: '$1 Style Oricorio', specifier: 'Style'},
    {regex: /^Silvally-([^-]*)$/, template: 'Type: $1 Silvally', specifier: 'Type:'},
    {regex: /^Minior-([^-]*)$/, template: '$1 Core Minior', specifier: 'Core'},
    {regex: /^Necrozma-([^-]*)-([^-]*)$/, template: '$1 $2 Necrozma'},
    {regex: /^Alcremie-([^-]*)(-| )([^-]*)$/, template: '$1 $3 Alcremie'},
    {regex: /^(Zacian|Zamazenta)-Hero$/, template: 'Hero of Many Battles $1', specifier: 'Hero of'},
    {regex: /^Urshifu-([^-]*)-([^-]*)$/, template: '$1 $2 Style Urshifu', specifier: 'Strike Style'},
    {regex: /^Calyrex-(.*)$/, template: '$1 Rider Calyrex', specifier: 'Rider'},
    {regex: /^Maushold-([^-]*)$/, template: 'Family of $1 Maushold', specifier: 'Family of'},
    {regex: /^Squawkabilly-([^-]*)$/, template: '$1 Plumage Squawkabilly', specifier: 'Plumage'},
    {regex: /^Tatsugiri-(.*)-Mega$/, template: '$1 Form Mega Tatsugiri', specifier: 'Form'},
    {regex: /^Dudunsparce-(.*)$/, template: '$1 Dudunsparce'},
    {regex: /^Ogerpon-([^-]*)$/, template: '$1 Mask Ogerpon', specifier: 'Mask'},
    {regex: /^Ogerpon-([^-]*)-Tera$/, template: '$1 Mask Terastallized Ogerpon', specifier: 'Mask'},
    {
      regex: /^(Deoxys|Dialga|Palkia|Giratina|Shaymin|Meloetta|Aegislash|Zygarde)-(.*)$/,
      template: '$2 Forme $1',
      specifier: 'Forme',
    },
    {regex: /^([^-]*)-Mega-(X|Y|Z)$/, template: 'Mega $1 $2'},
    {regex: /^([^-]*)-F-Mega$/, template: 'Mega $1 Female'},
    {regex: /^([^-]*)-M-Mega$/, template: 'Mega $1 Male'},
    {regex: /^([^-]*)-(Confined|Unbound)$/, template: '$1 $2'},
    {regex: /^([^-]*)-(Black|White)$/, template: '$2 $1'},
    {regex: /^([^-]*)-(Incarnate|Therian)$/, template: '$2 Forme $1', specifier: 'Forme'},
    {regex: /^Pikachu-(Original|Hoenn|Sinnoh|Unova|Kalos|Alola|Partner|World)$/, template: '$1 Cap Pikachu'},
    {regex: /^([^-]*)-Alola$/, template: 'Alolan $1'},
    {regex: /^([^-]*)-Alola-Totem$/, template: 'Totem Alolan $1'},
    {regex: /^([^-]*)-Totem$/, template: 'Totem $1'},
    {regex: /^([^-]*)-Galar$/, template: 'Galarian $1'},
    {regex: /^([^-]*)-Gmax$/, template: 'Gigantamax $1'},
    {regex: /^([^-]*)-Hisui$/, template: 'Hisuian $1'},
    {regex: /^([^-]*)-Paldea$/, template: 'Paldean $1'},
    {regex: /^Tauros-Paldea-([^-]*)$/, template: '$1 Bread Paldean Tauros', specifier: 'Bread'},
    {regex: /^([^-]*)-F$/, template: 'Female $1'},
    {regex: /^([^-]*)-M$/, template: 'Male $1'},
    {regex: /^Pikachu-(Belle|Libre)$/, template: 'Pikachu $1'},
    {regex: /^Pikachu-(Rock|Pop)-Star$/, template: 'Pikachu $1 Star'},
    {regex: /^Pikachu-([^-]*)$/, template: '$1 Pikachu'},
    {regex: /^([^-]*)-(Z|o|Oh|Lu|Pao|Chien|Yu)$/, template: '$1-$2'},
    {regex: /^([^-]*)-(.*)$/, template: '$2 Form $1', specifier: 'Form'},
  ];

  for (const fix of fixes) {
    const matches = fix.regex.exec(name);
    if (matches) {
      let newName = fix.template;
      for (let i = 1; i < matches.length; i++) {
        newName = newName.replace('$' + i, matches[i]);
      }
      return {name: newName, specifier: fix.specifier};
    }
  }

  return {name};
};

const leadingNumberToWords = (name) => {
  if (name.startsWith('10%')) {
    return 'Ten Percent' + name.substring(3);
  }
  if (name.startsWith('50%')) {
    return 'Fifty  Percent' + name.substring(3);
  }
  if (name.startsWith('10,000,000')) {
    return 'Ten Million' + name.substring(10);
  }
  return name;
};

/**
 * @param {String} name
 * @param {String} [formName]
 **/
const speciesToVariableName = (name, formName) => {
  let {name: newName, specifier} = convertSpeciesName(name, formName);
  newName = leadingNumberToWords(newName);
  if (specifier) {
    return newName.replace(specifier, '').trim();
  }
  return newName;
};

/**
 * @param {String} name
 * @param {String} [formName]
 **/
const speciesToWrittenName = (name, formName) => convertSpeciesName(name, formName).name;


module.exports = {
  formats,
  toAllCaps,
  leadingNumberToWords,
  speciesToVariableName,
  speciesToWrittenName,
};
