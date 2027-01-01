const fs = require('fs');
const path = require('path');
const {writeCppFile, getFullPath} = require('./utils');

const createHeader = (type, typeName, options) => {
  return `
/*
 * Runs a function with a certain ${typeName} tag based on the passed in enum.
 * The \`RunStruct\` type should be a struct that accepts one template parameter that will be one of the ${
    typeName} tags with a static \`run\` function.
 *
 * @code
 * template <typename Tag>
 * struct EmplaceTag {
 *   static void run(types::handle handle) { handle.emplace<Tag>(); }
 * };
 *
 * enumToTag<EmplaceTag>(dex::${type}::${options[0].enumName}, handle);
 * @endcode
 */`;
};

const createEnumToTagFile = (type, defaultReturnType, options, footer) => {
  const lines = [
    '#pragma once',
    '',
    '#include <Config/Require.hpp>',
    `#include <Types/Enums/${type}.hpp>`,
    '#include <utility>',
    '',
    'namespace pokesim::dex {',
  ];

  for (const {struct} of options) {
    lines.push(`struct ${struct};`);
  }

  const typeName = type.toLowerCase();
  lines.push(
    '',
    createHeader(type, typeName, options),
    'template <template <typename, typename...> typename RunStruct, typename... T, typename... RunArgs>',
    `constexpr auto enumToTag(${type} ${typeName}, RunArgs&&... args) {`,
    `switch (${typeName}) {`,
  );

  for (const {enumName, struct} of options) {
    lines.push(`case ${type}::${enumName}: return RunStruct<${struct}, T...>::run(std::forward<RunArgs>(args)...);`)
  }

  lines.push(
    '',
    'default: {',
    `POKESIM_REQUIRE_FAIL("No tag for this ${typeName} exists.");`,
    `using ReturnType = std::invoke_result_t<decltype(&RunStruct<${defaultReturnType}, T...>::run), RunArgs...>;`,
    'if constexpr (std::is_void_v<ReturnType>) {',
    'return;',
    '}',
    'else {',
    'return ReturnType{};',
    '}',
    '}',
    '}',
    '}',
  );

  if (footer) lines.push(footer);

  lines.push('}');

  writeCppFile(type + 'EnumToTag.hpp', 'src/Pokedex/EnumToTag', lines.join('\n'));
};

const fileToOption = (filePath) => {
  const options = [];
  const fileLines = fs.readFileSync(filePath, 'utf8').split('\n');
  for (let i = 0; i < fileLines.length; i++) {
    const line = fileLines[i];
    if (!line.startsWith('struct ')) continue;
    const nameLine = fileLines[i + 1];
    const struct = /struct (\w+) /.exec(line)[1];
    const enumName = /return \w+::(\w+);/.exec(nameLine)[1];
    options.push({struct, enumName});
  }
  return options;
};

const createEnumToTag = (type, defaultReturnType, footer) => {
  const folder = getFullPath('src', 'Pokedex', type);
  const typeFiles = fs.readdirSync(folder).filter(fileName => fileName.endsWith('.hpp') && fileName !== 'headers.hpp');
  const options = typeFiles.flatMap(fileName => fileToOption(path.join(folder, fileName)));

  let enumFile = fs.readFileSync(getFullPath('src', 'Types', 'Enums', type + '.hpp'), 'utf8');
  enumFile = enumFile.substring(enumFile.indexOf('enum class ' + type));

  options.sort((a, b) => enumFile.indexOf(a.enumName) - enumFile.indexOf(b.enumName));

  createEnumToTagFile(type, defaultReturnType, options, footer);
};

createEnumToTag('Species', 'Ditto');
