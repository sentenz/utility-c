// SPDX-License-Identifier: Apache-2.0

#include "utility-c/utils/xml.h"

#include <stdlib.h>
#include <string.h>
#include "utility-c/utils/fs.h"

static void internal_print(mxml_node_t* tree) {
  char* content = mxmlSaveAllocString(tree, MXML_NO_CALLBACK);
  printf("\n\n%s\n\n", content);
  free(content);
}

/* Parse numeric NodeIds without depending on a particular regex backend.
 * The namespace prefix is optional; when present it must contain digits.
 * Zero remains the public API's invalid/not-found sentinel.
 */
static uint32_t internal_parseIdentifier(const char* attribute, size_t* prefix_length) {
  if (attribute == NULL) {
    return 0;
  }

  const char* cursor = attribute;
  if (strncmp(cursor, "ns=", 3) == 0) {
    cursor += 3;
    const char* namespace_start = cursor;
    while (*cursor >= '0' && *cursor <= '9') {
      ++cursor;
    }
    if (cursor == namespace_start || *cursor != ';') {
      return 0;
    }
    ++cursor;
  }

  if (strncmp(cursor, "i=", 2) != 0) {
    return 0;
  }
  cursor += 2;
  if (prefix_length != NULL) {
    *prefix_length = (size_t)(cursor - attribute);
  }

  uint32_t value = 0;
  if (*cursor == '\0') {
    return 0;
  }

  for (; *cursor != '\0'; ++cursor) {
    if (*cursor < '0' || *cursor > '9') {
      return 0;
    }
    uint32_t digit = (uint32_t)(*cursor - '0');
    if (value > (UINT32_MAX - digit) / 10u) {
      return 0;
    }
    value = value * 10u + digit;
  }

  return value;
}

static mxml_node_t* internal_getItem(mxml_node_t* tree,
                                     const char* element,
                                     const char* sequence,
                                     const uint32_t identifier) {
  if (tree == NULL || element == NULL || sequence == NULL || identifier == 0) {
    return NULL;
  }

  mxml_node_t* node = mxmlFindElement(tree, tree, element, sequence, NULL, MXML_DESCEND);
  if (node == NULL) {
    return NULL;
  }

  /* Preserve the original lookup convention: use the first matching node's
   * namespace, since the public lookup API has no namespace parameter.
   */
  const char* first = mxmlElementGetAttr(node, sequence);
  size_t prefix_length = 0;
  if (internal_parseIdentifier(first, &prefix_length) == 0) {
    return NULL;
  }

  for (; node != NULL;
       node = mxmlFindElement(node, tree, element, sequence, NULL, MXML_DESCEND)) {
    const char* attribute = mxmlElementGetAttr(node, sequence);
    size_t candidate_prefix = 0;
    uint32_t value = internal_parseIdentifier(attribute, &candidate_prefix);
    if (value == identifier && candidate_prefix == prefix_length &&
        strncmp(attribute, first, prefix_length) == 0) {
      return node;
    }
  }

  return NULL;
}

/* Values can be directly inside the requested element or inside a typed
 * child (as in OPC UA XML). Never search beyond the requested subtree.
 */
static mxml_node_t* internal_getContent(mxml_node_t* item, const char* attribute) {
  mxml_node_t* section = mxmlFindElement(item, item, attribute, NULL, NULL, MXML_DESCEND);
  if (section == NULL) {
    return NULL;
  }

  mxml_node_t* child = mxmlFindElement(section, section, NULL, NULL, NULL, MXML_DESCEND);
  return child != NULL ? child : section;
}

mxml_node_t* xml_fromString(const char* str) {
  return mxmlLoadString(NULL, str, MXML_OPAQUE_CALLBACK);
}

bool xml_createFile(const char* path, const char* filename) {
  if (fs_existFile(path, filename)) {
    return true;
  }

  if (!fs_writeFile(path, filename, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n\0")) {
    return false;
  }

  return true;
}

mxml_node_t* xml_readFile(const char* path, const char* filename) {
  FILE* file = fs_openFile(path, filename, "r\0");
  if (file == NULL) {
    return NULL;
  }

  mxml_node_t* tree = mxmlLoadFile(NULL, file, MXML_OPAQUE_CALLBACK);
  if (tree == NULL) {
    fs_closeFile(file);

    return NULL;
  }

  fs_closeFile(file);

  return tree;
}

bool xml_writeFile(const char* path, const char* filename, mxml_node_t* tree) {
  if (tree == NULL) {
    return false;
  }

  FILE* file = fs_openFile(path, filename, "w\0");
  if (file == NULL) {
    return NULL;
  }

  if (mxmlSaveFile(tree, file, MXML_NO_CALLBACK) > 0) {
    fs_closeFile(file);

    return false;
  }

  fs_closeFile(file);

  return true;
}

bool xml_updateFile(const char* path, const char* filename, mxml_node_t* tree) {
  FILE* file = fs_openFile(path, filename, "a+\0");
  if (file == NULL) {
    return NULL;
  }

  if (mxmlSaveFile(tree, file, MXML_NO_CALLBACK) > 0) {
    fs_closeFile(file);

    return false;
  }

  fs_closeFile(file);

  return true;
}

bool xml_resetFile(const char* path, const char* filename, mxml_node_t* initial) {
  mxml_node_t* tree = xml_readFile(path, filename);
  if (tree == NULL) {
    return false;
  }

  for (mxml_node_t* node = mxmlFindElement(tree, tree, "UAVariable", NULL, NULL, MXML_DESCEND);
       node != NULL;
       node = mxmlFindElement(node, tree, "UAVariable", NULL, NULL, MXML_DESCEND)) {
    uint32_t identifier = xml_findIdentifier(node, "NodeId");

    if (!xml_existIdentifier(initial, "UAVariable", "NodeId", identifier)) {
      continue;
    }

    char* value = xml_getAttribute(initial, "UAVariable", "NodeId", "Value", identifier);
    if (value == NULL) {
      continue;
    }

    bool ok = xml_setAttribute(tree, "UAVariable", "NodeId", "Value", identifier, value);
    if (!ok) {
      continue;
    }
  }

  if (!xml_writeFile(path, filename, tree)) {
    xml_free(tree);

    return false;
  }

  xml_free(tree);

  return true;
}

bool xml_existIdentifier(mxml_node_t* tree,
                         const char* element,
                         const char* sequence,
                         const uint32_t identifier) {
  mxml_node_t* item = internal_getItem(tree, element, sequence, identifier);
  if (item == NULL) {
    return false;
  }

  return true;
}

uint32_t xml_findIdentifier(mxml_node_t* node, const char* sequence) {
  return internal_parseIdentifier(xml_parseAttribute(node, sequence), NULL);
}

mxml_node_t* xml_getIdentifier(mxml_node_t* tree,
                               const char* element,
                               const char* sequence,
                               const uint32_t identifier) {
  return internal_getItem(tree, element, sequence, identifier);
}

char* xml_parseAttribute(mxml_node_t* node, const char* attribute) {
  if (node == NULL || attribute == NULL) {
    return NULL;
  }

  return (char*)mxmlElementGetAttr(node, attribute);
}
bool xml_setAttribute(mxml_node_t* tree,
                      const char* element,
                      const char* sequence,
                      const char* attribute,
                      const uint32_t identifier,
                      const char* str) {
  if (tree == NULL || element == NULL || sequence == NULL || attribute == NULL || identifier == 0 ||
      str == NULL) {
    return false;
  }

  mxml_node_t* item = internal_getItem(tree, element, sequence, identifier);
  if (item == NULL) {
    return false;
  }

  mxml_node_t* content = internal_getContent(item, attribute);
  if (content == NULL) {
    return false;
  }

  if (mxmlSetOpaque(content, str) != 0) {
    return false;
  }

  return true;
}

char* xml_getAttribute(mxml_node_t* tree,
                       const char* element,
                       const char* sequence,
                       const char* attribute,
                       const uint32_t identifier) {
  if (tree == NULL || element == NULL || sequence == NULL || attribute == NULL || identifier == 0) {
    return NULL;
  }

  mxml_node_t* item = internal_getItem(tree, element, sequence, identifier);
  if (item == NULL) {
    return NULL;
  }

  mxml_node_t* content = internal_getContent(item, attribute);
  if (content == NULL) {
    return NULL;
  }

  const char* value = mxmlGetOpaque(content);
  if (value == NULL || value[0] == '\n') {
    return NULL;
  }

  return value;
}

void xml_free(mxml_node_t* tree) {
  if (tree == NULL) {
    return;
  }

  mxmlDelete(tree);
}
