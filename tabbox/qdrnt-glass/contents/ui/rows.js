/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

.pragma library

// A window wider than this many times the height of its row gets lower instead
const Widest = 2.4;
// Room for the icon of a window that is nearly a line
const Narrowest = 56;
// Rows get no lower than this: then they scroll
const Lowest = 72;

// A window in a row, in its proportions and never larger than it is
function fit(size, height) {
    const zoom = Math.min(1, height / size.height, height * Widest / size.width);
    return {width: Math.max(1, Math.round(size.width * zoom)), height: Math.max(1, Math.round(size.height * zoom))};
}

// How many go in each row, and how wide that is
function wrap(widths, gap, room) {
    const rows = [];
    for (const width of widths) {
        const row = rows[rows.length - 1];
        if (row && row.width + gap + width <= room) {
            row.width += gap + width;
            row.count++;
        } else {
            rows.push({width, count: 1});
        }
    }
    return rows;
}

// Where windows of these sizes go on a pane of at most `room`: in rows as tall as they can be, up
// to `tallest`, with `foot` below each for its name, and `gap.width` and `gap.height` in between.
// Places are from the middle of the pane, which stays where it is when the pane gets another size.
function arrange(sizes, room, tallest, gap, foot) {
    let height = tallest, pictures, widths, rows;
    for (;; height *= 0.95) {
        pictures = sizes.map(size => fit(size, height));
        widths = pictures.map(picture => Math.max(Narrowest, picture.width));
        rows = wrap(widths, gap.width, room.width);
        if (rows.length * (height + foot + gap.height) - gap.height <= room.height || height <= Lowest) {
            break;
        }
    }

    // as narrow as these many rows can be, so that the last one isn't a single window
    let narrow = Math.max(0, ...widths), wide = room.width;
    while (rows.length > 1 && wide - narrow > 1) {
        const middle = (narrow + wide) / 2;
        const tried = wrap(widths, gap.width, middle);
        if (tried.length > rows.length) {
            narrow = middle;
        } else {
            wide = middle;
            rows = tried;
        }
    }

    // a row is as tall as what is in it
    const places = [];
    let next = 0, top = 0, bottom = 0;
    rows.forEach((row, number) => {
        const inRow = pictures.slice(next, next + row.count);
        bottom = top + Math.max(...inRow.map(picture => picture.height));
        let left = -row.width / 2;
        for (const picture of inRow) {
            const slot = widths[next++];
            places.push({x: Math.round(left + (slot - picture.width) / 2), y: bottom - picture.height, width: picture.width, height: picture.height, row: number});
            left += slot + gap.width;
        }
        bottom += foot;
        top = bottom + gap.height;
    });
    for (const place of places) {
        place.y -= Math.round(bottom / 2);
    }
    return {places, width: Math.max(0, ...rows.map(row => row.width)), height: bottom};
}

// The one above or below: the nearest in the next row, and round from the last to the first
function vertical(places, current, step) {
    const from = places[current];
    const rows = places[places.length - 1].row + 1;
    const row = (from.row + step + rows) % rows;
    const middle = place => place.x + place.width / 2;
    let best = current, least = Infinity;
    places.forEach((place, index) => {
        const distance = Math.abs(middle(place) - middle(from));
        if (place.row === row && distance < least) {
            best = index;
            least = distance;
        }
    });
    return best;
}
