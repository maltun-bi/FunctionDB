# Query Language

This documentation was created with AI assistance.

FunctionDB accepts one statement per query. Every statement must end with a
semicolon (`;`). Keywords are case-insensitive; function and identifier names
keep the spelling used when they are registered.

## Tokens

| Token | Meaning | Example |
| --- | --- | --- |
| Keyword | Starts a statement or selects an option; see the keyword groups below. | `SELECT`, `TOPK` |
| Identifier | Name of a registered function. | `fit` |
| Variable | Zero-based coordinate of the current data point. | `x0`, `x12` |
| Parameter | Zero-based parameter of a registered function. | `p0`, `p1` |
| Number | Integer or decimal number. A leading minus is parsed as a unary operator. | `12`, `3.5`, `-2` |
| Arithmetic operator | Calculates a numeric expression. | `+`, `-`, `*`, `/`, `^` |
| Comparison operator | Compares two numeric expressions in a predicate. | `>`, `<`, `>=`, `<=`, `==` |
| Delimiter | Groups expressions, lists, or data points. | `()`, `{}`, `[]`, `,` |
| Semicolon | Ends the statement. | `;` |

Coordinates and parameters start at zero: `x0` is the first coordinate, and
`p0` is the first function parameter. The database dimension determines which
coordinate indexes are valid. Parameter tokens (`p0`, `p1`, ...) are only
allowed in a `REGISTER FUNCTION` body, where indexes must be consecutive from
`p0`.

## Keywords

| Group | Keywords | Purpose |
| --- | --- | --- |
| Statements | `SELECT`, `INSERT`, `DELETE`, `REGISTER`, `FUNCTION` | Search, add or delete data, or register a function. |
| Filtering | `WHERE`, `AND`, `OR`, `NOT` | Filter search results with predicates. |
| Result limits and order | `TOPK`, `ORDER`, `ID`, `SCORE`, `ASC`, `DESC`, `UPPERTHRESHOLD`, `LOWERTHRESHOLD` | Limit results and choose a result ordering. |
| Error metric | `ERROR`, `NONE`, `ABSOLUTE`, `SQUARED` | Choose residual error. |
| Aggregation | `AGGREGATION`, `SUM`, `MEAN`, `MAXIMUM`, `MINIMUM`  | Combine errors from selected residuals. |
| Score mapping | `SCORE`, `NONE`, `INVERSEONEPLUS` | Map aggregate error to a similarity score. |

The default error metric is NONE, the default aggregation is SUM, and
the default score mapping is also NONE.

## Statements

### Select

Select one function or a brace-enclosed list. Inline arithmetic expressions can
use coordinates; registered functions can be called with numeric parameters.
When a list is used, each selected result contributes a residual to the
similarity calculation.

`TOPK` keeps at most the requested number of results. Use `ORDER` to sort
results independently of `TOPK`: choose `ID` or `SCORE`, then `ASC` or `DESC`.
For example, `ORDER SCORE ASC` sorts from the lowest score to the highest, and
`ORDER ID DESC` sorts from the highest ID to the lowest. `TOPK` without an
`ORDER` modifier keeps the existing ascending-score order.

```text
SELECT {x1 - x0, x1 - 2 * x0}
    ERROR ABSOLUTE
    AGGREGATION MEAN
    SCORE INVERSEONEPLUS
    TOPK 5
    ORDER SCORE DESC;
```

For example, `SELECT zeroMAE TOPK 5 ORDER SCORE ASC;` returns up to five results
with the lowest scores first. `SELECT x0 ORDER ID ASC;` orders all results by
their IDs without limiting the result count.

Available arithmetic operators are `+`, `-`, `*`, `/`, and `^`. Parentheses
group expressions. From tightest to loosest, the parser applies unary minus,
exponentiation, multiplication and division, then addition and subtraction.
Exponentiation is right-associative.

### Filter with `WHERE`

Predicates compare numeric expressions and can be combined with `AND`, `OR`,
`NOT`, and parentheses:

```text
SELECT x1 - x0 WHERE x0 >= 0 AND (x1 < 10 OR x1 == 12);
```

Supported comparisons are `>`, `<`, `>=`, `<=`, and `==`.

### Insert data points

Each bracketed point must contain exactly as many values as the database has
dimensions:

```text
INSERT [1.0, 2.0], [3.0, 4.0];
```

### Delete data points

Delete points by their numeric IDs:

```text
DELETE 0, 3;
```

### Register a function

Use `p0`, `p1`, and so on for function parameters. Parameter indexes must be
consecutive, starting at `p0`:

```text
REGISTER FUNCTION x0 - p0
    ERROR ABSOLUTE
    AGGREGATION MEAN
    SCORE INVERSEONEPLUS
    fit;

SELECT fit(2.5) TOPK 3;
```

## Built-in functions

The database registers `zeroMAE` and `identityMAE` automatically. They can be
selected by name, for example:

```text
SELECT zeroMAE;
SELECT identityMAE TOPK 5;
```
