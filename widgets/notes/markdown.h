/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QString>

// Markdown files as the rich text of the editor, and back
namespace Markdown
{
QString toHtml(const QString &markdown);

// What `source` is after its text was changed to `html`. What wasn't changed stays as it is in the source, and only
// the rest is written anew: Qt keeps no front matter, comments or line breaks, and its HTML no quotes or code blocks.
QString fromHtml(const QString &html, const QString &source);
}
