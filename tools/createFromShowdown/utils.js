require('fs').existsSync(__dirname + '/../pokemon-showdown') ||
  (console.error('Add the Pokemon Showdown library to the `tools` folder.'), process.exit(1));
const {Dex, ModdedDex} = require('../pokemon-showdown/dist/sim/dex');
const {compare} = require('../pokemon-showdown/dist/lib/utils');
const {BasicEffect} = require('../pokemon-showdown/dist/sim/dex-data');
const {Format} = require('../pokemon-showdown/dist/sim/dex-formats');

/** @type {{game: String; mod: String; gameEnum: String; dex: ModdedDex}[]} **/
const FORMATS = [
  {game: 'Red, Blue, & Yellow', mod: 'gen1'},
  {game: 'Gold, Silver, & Crystal', mod: 'gen2'},
  {game: 'Ruby, Sapphire, & Emerald', mod: 'gen3'},
  {game: 'Diamond, Pearl, & Platinum', mod: 'gen4pt'},
  {game: 'Heart Gold & Soul Silver', mod: 'gen4'},
  {game: 'Black & White', mod: 'gen5bw1'},
  {game: 'Black 2 & White 2', mod: 'gen5'},
  {game: 'X & Y', mod: 'gen6xy'},
  {game: 'Omega Ruby & Alpha Sapphire', mod: 'gen6'},
  {game: 'Sun & Moon', mod: 'gen7sm'},
  {game: 'Ultra Sun & Ultra Moon', mod: 'gen7'},
  {game: 'Let\'s Go Pikachu & Eevee', mod: 'gen7letsgo'},
  {game: 'Sword & Shield', mod: 'gen8'},
  {game: 'Brilliant Diamond & Shining Pearl', mod: 'gen8bdsp'},
  {game: 'Scarlet & Violet', mod: 'gen9'},
  {game: 'Champions', mod: 'champions'},
];

/** @param {String} name **/
const replaceChars = name => name.replaceAll('\'', '').replaceAll('é', 'e').replace(/\W$/, '');

/** @param {String} name **/
const toAllCaps = name => replaceChars(name).toUpperCase().replace(/[^A-Z0-9]+/g, '_');

/** @param {String} name **/
const toCamelCase = name => replaceChars(name).replace(/\W+\w/g, (subString) => subString.at(-1).toUpperCase());

FORMATS.forEach(format => {
  format.gameEnum = toAllCaps(format.game);
  format.dex = Dex.forFormat(new Format(format));
});
const LATEST_GAME_ENUM = FORMATS.at(-1).gameEnum;

const directChanges = {
  'Pikachu-Cosplay': {name: 'Cosplay Pikachu'},
  'Pikachu-PhD': {name: 'Pikachu, Ph.D.'},
  'Nidoran-F': {name: 'Nidoran Female'},
  'Nidoran-M': {name: 'Nidoran Male'},
  'Arceus-Normal': {name: 'Arceus'},
  'Darmanitan-Standard': {name: 'Standard Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Zen': {name: 'Zen Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Galar': {name: 'Galarian Standard Mode Darmanitan', specifier: 'Mode'},
  'Darmanitan-Galar-Zen': {name: 'Galarian Zen Mode Darmanitan', specifier: 'Mode'},
  'Greninja-Ash': {name: 'Ash-Greninja'},
  'Vivillon-Pokeball': {name: 'Poké Ball Pattern Vivillon', specifier: 'Pattern'},
  'Greninja-Bond': {name: 'Battle Bond Greninja'},
  'Floette-Eternal': {name: 'Eternal Flower Floette', specifier: 'Flower'},
  'Furfrou-Natural': {name: 'Natural Form Furfrou', specifier: 'Form'},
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
  {regex: /^Zygarde-([^-]*)\/Power-Construct$/, template: '$1 Forme Zygarde (Power Construct)', specifier: 'Forme'},
  {regex: /^Oricorio-(.*)$/, template: '$1 Style Oricorio', specifier: 'Style'},
  {regex: /^Silvally-([^-]*)$/, template: 'Type: $1 Silvally', specifier: 'Type:'},
  {regex: /^Minior-Meteor\/([^-]*)$/, template: '$1 Meteor Minior'},
  {regex: /^Minior-([^-]*)$/, template: '$1 Core Minior'},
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
  {regex: /^([^-]*)-F-Mega$/, template: 'Female Mega $1'},
  {regex: /^([^-]*)-M-Mega$/, template: 'Male Mega $1'},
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

/**
 * @param {String} name
 * @param {String} [formName]
 * @returns {{name: String; specifier?: String}}
 **/
const convertSpeciesName = (name, formName) => {
  if (formName) {
    name += '-' + formName;
  }

  if (directChanges[name]) {
    return directChanges[name];
  }
  name = name.replaceAll('’', '\'');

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

/** @param {String} name **/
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

/** @param {Dex.Species} species **/
const hasInterchangeableForms = (species) => {
  if (!species.baseForme) {
    return false;
  }
  const hasBattleOnlyForm = species.otherFormes?.some(form => {
    const formData = Dex.species.get(form);
    return formData.battleOnly === species.name && !formData.requiredItem && !formData.requiredTeraType;
  });

  return !!species.cosmeticFormes || hasBattleOnlyForm ||
         species.name === 'Xerneas' /* Undo a technically correct change Showdown made */;
};

/** @param {Dex.Species} species **/
const getAllSpeciesForms = (species) => {
  const {formeOrder} = species;
  if (!formeOrder) {
    return undefined;
  }

  if (new Set(formeOrder).size !== formeOrder.length) {
    if (species.num === 718) {
      return [
        'Zygarde-50%',
        'Zygarde-10%',
        'Zygarde-10%/Power-Construct',
        'Zygarde-50%/Power-Construct',
        'Zygarde-Complete',
        'Zygarde-Mega',
      ];
    }

    if (species.num === 774) {
      return [
        'Minior',
        'Minior-Meteor/Red',
        'Minior-Meteor/Orange',
        'Minior-Meteor/Yellow',
        'Minior-Meteor/Green',
        'Minior-Meteor/Blue',
        'Minior-Meteor/Indigo',
        'Minior-Meteor/Violet',
        'Minior-Red',
        'Minior-Orange',
        'Minior-Yellow',
        'Minior-Green',
        'Minior-Blue',
        'Minior-Indigo',
        'Minior-Violet',
      ];
    }

    throw new Error(`Species ${species.name} has duplicate form names: ${formeOrder.join()}`)
  }

  const forms = [];
  if (hasInterchangeableForms(species)) {
    forms.push(species.name);
  }

  for (const form of formeOrder) {
    forms.push(species.name === form && species.baseForme ? form + '-' + species.baseForme : form);
  }

  return forms;
};

/**
 * @typedef {{game: String; value: String}} ValueOption
 **/

/** @returns {ValueOption} **/
const createValueOption = (game, value, cppType) => {
  switch (cppType) {
    case 'Species':
    case 'Item':
    case 'Move':
    case 'Ability':
    case 'Gender':
    case 'Type': {
      value = `${cppType}::${toAllCaps(value)}`;
      break;
    }
    case 'SpeciesTypes': {
      value = `{${value.map(type => 'Type::' + toAllCaps(type)).join()}}`;
      break;
    }
    case 'std::string_view': {
      value = `"${value}"`;
      break;
    }
    case 'SpeciesProperty': {
      value = value.map(property => `${cppType}::${toAllCaps(property)}`).join(' | ');
      break;
    }
    case 'bool': {
      value = value.toString();
      break;
    }
    default: {
      value += 'U';
    }
  }

  return {game, value};
};

/**
 * @param {String} name
 * @param {'species'|'items'|'moves'|'abilities'} kind
 * @param {String} cppType
 * @param {(dexData: BasicEffect, dex: ModdedDex) => any} getProperty
 **/
const valueOptionsByFormat = (name, kind, cppType, getProperty) => {
  const options = [];
  for (let i = FORMATS.length - 1; i >= 0; i--) {
    const format = FORMATS[i];
    const dexData = format.dex[kind].get(name);

    const value = getProperty(dexData, format.dex);
    if (value === undefined) continue;

    const lastOption = options.at(-1);

    if (!lastOption || compare(lastOption.value, value)) {
      options.push({game: format.gameEnum, value});
      if (lastOption) {
        lastOption.game = FORMATS[i + 1].gameEnum;
      }
    }
  }

  return options.map(option => createValueOption(option.game, option.value, cppType));
};

/**
 * @param {String} cppType
 * @param {String} name
 * @param {ValueOption[] | String} options
 **/
const createStructMethod = (cppType, name, options) => {
  if (!Array.isArray(options)) {
    options = [createValueOption('', options, cppType)];
  }

  let method = `static constexpr ${cppType} ${name}(`;
  if (options.length === 1) {
    if (cppType !== 'std::string_view') {
      method += 'GameMechanics';
    }

    return method + `) { return ${options[0].value}; }`;
  }

  method += 'GameMechanics gameMechanics) { ';
  if (options.length === 2) {
    const [newer, older] = options;
    let operator = LATEST_GAME_ENUM === newer.game ? '==' : '>=';
    let newerValue = newer.value;
    let olderValue = older.value;

    if (cppType === 'bool') {
      if (newerValue === 'false') {
        operator = operator === '==' ? '!=' : '<';
      }
      return method + ` return gameMechanics ${operator} GameMechanics::${newer.game}; }`;
    }

    if (newerValue.startsWith('{')) {
      newerValue = cppType + newerValue;
      olderValue = cppType + olderValue;
    }
    return method + ` return gameMechanics ${operator} GameMechanics::${newer.game} ? ${newerValue} : ${olderValue}; }`;
  }

  method += '\n';
  for (let i = 0; i < options.length - 1; i++) {
    let operator = '>=';
    const option = options[i];
    if (FORMATS.findIndex(format => option.game === format.gameEnum) ===
          FORMATS.findIndex(format => options[i - 1]?.game === format.gameEnum) - 1 ||
        option.game === LATEST_GAME_ENUM) {
      operator = '==';
    }
    method += `if (gameMechanics ${operator} GameMechanics::${options[i].game}) return ${options[i].value};\n`;
  }
  return method + `return ${options.at(-1).value}; }`;
};

module.exports = {
  FORMATS,
  createStructMethod,
  createValueOption,
  getAllSpeciesForms,
  hasInterchangeableForms,
  leadingNumberToWords,
  speciesToVariableName,
  speciesToWrittenName,
  toAllCaps,
  toCamelCase,
  valueOptionsByFormat,
};
