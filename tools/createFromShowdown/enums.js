const fs = require('fs');
const {Dex} = require('../pokemon-showdown/dist/sim/dex');
const {Format} = require('../pokemon-showdown/dist/sim/dex-formats');
const {writeCppFile, getFullPath} = require('../utils');
const {formats, toAllCaps, speciesToVariableName} = require('./utils');

const ENUM_FOLDER = 'src/Types/Enums/';

const writeEnumFile = (name, header, enums, footer) => {
  writeCppFile(name + '.hpp', ENUM_FOLDER, [
    '#pragma once',
    '',
    '#include <cstdint>',
    '',
    header.trim(),
    ...enums,
    '};',
    '',
    footer,
    '}',
  ].join('\n'));
};

const createEnumEntry = (name, value) => `${name} = ${value}U,`;

const createGameMechanics = () => {
  const header = `
namespace pokesim {
/**
  * Games the simulator draws mechanics and data from.
  * The highest 4 bits represent the generation and the lowest 4 bits represent the order the game was released
  * within that generation.
  * Example: Omega Ruby & Alpha Sapphire
  * | 0 1 1 0     0 0 0 1 |
  * |    6     |     1    |
  * |    Gen 6 | 2nd Game |
  **/
enum class GameMechanics : std::uint8_t {
  NONE = 0U,
`;

  const enums = [];

  let lastGeneration = 0;
  let successiveGeneration = 0;
  for (const format of formats) {
    const dex = Dex.forFormat(new Format({mod: format.name}));

    const gen = dex.gen;
    if (gen === lastGeneration) {
      successiveGeneration++;
    }
    else {
      lastGeneration = gen;
      successiveGeneration = 0;
    }

    const enumName = toAllCaps(format.game);
    const value = `0x${gen.toString(16)}${successiveGeneration.toString(16)}`;
    enums.push(createEnumEntry(enumName, value));
  }

  enums.push('', `LATEST = ${toAllCaps(formats.at(-1).game)},`);

  const footer = `static constexpr std::uint8_t TOTAL_GAME_MECHANICS_COUNT = ${enums.length}U;`;

  writeEnumFile('GameMechanics', header, enums, footer);
};

const createSpecies = () => {
  const header = `
namespace pokesim::dex {
/**
 * @brief Pokemon and Pokemon form name.
 *
 * @details Pokemon that have multiple forms will have their base form and alternate forms listed here.
 * However, if none of a Pokemon's forms are cosmetic (i.e. change nothing expect appearance), the forms cannot be
 * changed during battle, and no true base form exists, then the Pokemon's species name without a form specifier is
 * omitted. For example:
 *  - \`VENUSAUR\`, \`MEGA_VENUSAUR\`, and \`GIGANTAMAX_VENUSAUR\` are all listed because Venusaur changes into the other
 * forms mid-battle.
 *  - \`GASTRODON\`, \`WEST_SEA_GASTRODON\`, and \`EAST_SEA_GASTRODON\` are all listed because although Gastrodon's forms
 * are permanent, their only difference is how they look.
 *  - \`PLANT_CLOAK_WORMADAM\`, \`SANDY_CLOAK_WORMADAM\`, and \`TRASH_CLOAK_WORMADAM\` are listed while \`WORMADAM\` is not
 * because the Wormadam forms have different types, stats, and moves; their forms are permanent; and there is no base
 * Wormadam.
 *
 * The lowest 11 bits of an enum's value is a species' Pokedex number and the highest 5 bits are the form index.
 * For example:
 * | 0 0 0 0 0    0 0 0 0 0 0 0 0 0 1 1 | Venusaur (Pokedex #3, first form)
 * | 0 0 0 0 1    0 0 0 0 0 0 0 0 0 1 1 | Mega Venusaur (Pokedex #3, second form)
 * | 1 1 1 1 1    0 0 0 0 0 0 0 0 0 1 1 | Gigantamax Venusaur (Pokedex #3, "last" form since G-Max forms have no order)

 * | 0 0 0 0 0    0 0 1 1 0 1 0 0 1 1 1 | Gastrodon (Pokedex #423, first form)
 * | 0 0 0 0 1    0 0 1 1 0 1 0 0 1 1 1 | West Sea Gastrodon (Pokedex #423, second form)
 * | 0 0 0 1 0    0 0 1 1 0 1 0 0 1 1 1 | East Sea Gastrodon (Pokedex #423, third form)
 *
 * | 0 0 0 0 0    0 0 1 1 0 0 1 1 1 0 1 | Plant Cloak Wormadam (Pokedex #413, first form)
 *
 * | 0 0 0 1 1    0 0 1 1 1 1 0 0 0 0 0 | Galarian Zen Mode Darmanitan (Pokedex #480, fourth form)
 *
 * | 1 0 0 1 0    0 1 0 0 0 1 1 1 0 1 0 | Silvally Fairy (Pokedex #570, eighteenth form)
 */
enum class Species : std::uint16_t {
  NO_SPECIES = 0U,
`;

  const enums = [];
  const speciesList = Dex.species.all().slice();
  speciesList.sort((a, b) => a.num - b.num);
  const namesAdded = new Set();
  const valuesAdded = new Set();

  const addEnum = (name, dexNum, index) => {
    if (namesAdded.has(name)) {
      return false;
    }
    namesAdded.add(name);

    if (dexNum >= 2 ** 11) {
      throw new Error(`Dex# ${dexNum} is greater than allowed.`);
    }
    if (index >= 2 ** 5) {
      throw new Error(`Index ${index} is greater than allowed.`);
    }

    const value = `0B${index.toString(2).padStart(5, '0')}${dexNum.toString(2).padStart(11, '0')}`;
    if (valuesAdded.has(value)) {
      throw new Error(
        `Repeated species enum value. Species: ${name}, Dex#: ${dexNum}, Index: ${index}, Value: ${value}`);
    }
    valuesAdded.add(value);

    enums.push(createEnumEntry(toAllCaps(name), value));
    return true;
  };

  for (const species of speciesList) {
    if (species.num < 1 || species.isCosmeticForme) continue;
    const dexNum = species.num;
    let index = 0;

    if (species.formeOrder) {
      const hasBattleOnlyForm = species.otherFormes?.some(form => {
        const formData = Dex.species.get(form);
        return formData.battleOnly === species.name && !formData.requiredItem && !formData.requiredTeraType;
      });
      if (species.cosmeticFormes || hasBattleOnlyForm ||
          species.name === 'Xerneas' /* Undo a technically correct change Showdown made */) {
        if (addEnum(speciesToVariableName(species.name), dexNum, index)) {
          index++;
        }
      }
      for (const form of species.formeOrder) {
        const formeName =
          species.name === form ? speciesToVariableName(form, species.baseForme) : speciesToVariableName(form);
        if (addEnum(formeName, dexNum, index)) {
          index++;
        }
      }
    }
    else {
      switch (species.forme) {
        case 'Gmax': index = 31; break;
        case 'Low-Key-Gmax':
        case 'Rapid-Strike-Gmax': index = 30; break;
      }

      addEnum(speciesToVariableName(species.name, species.baseForme), dexNum, index);
    }
  }

  const footer = `static constexpr std:: uint16_t TOTAL_SPECIES_COUNT = ${enums.length}U; `;

  writeEnumFile('Species', header, enums, footer);
};

const createItems = () => {
  const header = `
namespace pokesim::dex {
  // Pokemon item name
  enum class Item : std::uint16_t {
    NO_ITEM = 0U,
      `;

  const enums = [];
  const items = Dex.items.all().slice();
  items.sort((a, b) => a.num - b.num);
  for (const item of items) {
    if (item.num < 1) continue;

    enums.push(createEnumEntry(toAllCaps(item.name), item.num));
  }

  const footer = `static constexpr std::uint16_t TOTAL_ITEM_COUNT = ${enums.length}U;`;
  writeEnumFile('Item', header, enums, footer);
};

const createMoves = () => {
  const header = `
namespace pokesim::dex {
  // Pokemon move name
  enum class Move : std::uint16_t {
    NO_MOVE = 0U,
      `;

  const enums = [];
  const moves = Dex.moves.all().slice();
  moves.sort((a, b) => a.num - b.num);
  for (const move of moves) {
    if (move.num < 1) continue;

    if (move.placeholderFor === 'Hidden Power' || move.isNonstandard === 'Gmax') {
      continue;
    }

    let moveName = move.name;
    let enumComment = '';
    switch (move.name) {
      case '10,000,000 Volt Thunderbolt': moveName = 'Ten Million Volt Thunderbolt'; break;
      case 'Sing': {
        moveName = 'Sing (Move)';
        enumComment = ' // Many math libraries define `SING` as a macro';
        break;
      }
    }
    const enumName = toAllCaps(moveName);
    enums.push(createEnumEntry(enumName, move.num) + enumComment);
  }

  const multiFormMoveNames = [
    'Hidden Power Fighting',
    'Hidden Power Flying',
    'Hidden Power Poison',
    'Hidden Power Ground',
    'Hidden Power Rock',
    'Hidden Power Bug',
    'Hidden Power Ghost',
    'Hidden Power Steel',
    'Hidden Power Fire',
    'Hidden Power Water',
    'Hidden Power Grass',
    'Hidden Power Electric',
    'Hidden Power Psychic',
    'Hidden Power Ice',
    'Hidden Power Dragon',
    'Hidden Power Dark',
    'Hidden Power Fairy',
    'G-Max Wildfire',
    'G-Max Befuddle',
    'G-Max Volt Crash',
    'G-Max Gold Rush',
    'G-Max Chi Strike',
    'G-Max Terror',
    'G-Max Resonance',
    'G-Max Cuddle',
    'G-Max Replenish',
    'G-Max Malodor',
    'G-Max Stonesurge',
    'G-Max Wind Rage',
    'G-Max Stun Shock',
    'G-Max Finale',
    'G-Max Depletion',
    'G-Max Gravitas',
    'G-Max Volcalith',
    'G-Max Sandblast',
    'G-Max Snooze',
    'G-Max Tartness',
    'G-Max Sweetness',
    'G-Max Smite',
    'G-Max Steelsurge',
    'G-Max Meltdown',
    'G-Max Foam Burst',
    'G-Max Centiferno',
    'G-Max Vine Lash',
    'G-Max Cannonade',
    'G-Max Drum Solo',
    'G-Max Fireball',
    'G-Max Hydrosnipe',
    'G-Max One Blow',
    'G-Max Rapid Flow',
  ];

  for (let i = 0; i < multiFormMoveNames.length; i++) {
    const name = multiFormMoveNames[i];
    enums.push(createEnumEntry(toAllCaps(name), 2 ** 16 - (1 + i)));
  }

  const footer = `static constexpr std::uint16_t TOTAL_MOVE_COUNT = ${enums.length}U;`;
  writeEnumFile('Move', header, enums, footer);
};

const createAbilities = () => {
  const header = `
namespace pokesim::dex {
  // Pokemon ability name
  enum class Ability : std::uint16_t {
    NO_ABILITY = 0U,
      `;

  const enums = [];
  const abilities = Dex.abilities.all().slice();
  abilities.sort((a, b) => a.num - b.num);
  for (const ability of abilities) {
    if (ability.num < 1) continue;

    enums.push(createEnumEntry(toAllCaps(ability.name), ability.num));
  }

  const footer = `static constexpr std::uint16_t TOTAL_ABILITY_COUNT = ${enums.length}U;`;
  writeEnumFile('Ability', header, enums, footer);
};

const createVolatiles = () => {
  const header = `
namespace pokesim::dex {
  // Pokemon volatile condition name
  enum class Volatile : std::uint8_t {
    NO_VOLATILE = 0U,
      `;

  const existingEnumsFile = fs.readFileSync(getFullPath(ENUM_FOLDER, 'Volatile.hpp'), 'utf8');
  const enums = existingEnumsFile.substring(existingEnumsFile.indexOf('0U,') + 3, existingEnumsFile.indexOf('}'))
                  .trim()
                  .split('\n')
                  .map(line => line.trim());
  let effects = Dex.abilities.all().slice();
  effects = effects.concat(Dex.items.all());
  effects = effects.concat(Dex.moves.all());
  effects = effects.filter(effect => effect.condition);
  effects = effects.concat(Object.values(Dex.data.Conditions).filter(condition => !condition.effectType))
  effects.sort((a, b) => a.name.localeCompare(b.name));
  for (const effect of effects) {
    if (effect.num !== undefined && effect.num < 1) continue;

    const newEnum = `${toAllCaps(effect.name)},`;
    if (!enums.includes(newEnum)) {
      enums.push(newEnum);
    }
  }

  const footer = `static constexpr std::uint8_t TOTAL_VOLATILE_COUNT = ${enums.length}U;`;
  writeEnumFile('Volatile', header, enums, footer);
};

createGameMechanics();
createSpecies();
createItems();
createMoves();
createAbilities();
createVolatiles();
