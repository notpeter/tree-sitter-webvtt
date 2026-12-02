const tag = ($, body) => seq(alias($._tag_start, '<'), token.immediate(body), '>');

const lineText = /(?:[^\r\n-]|-[^\r\n-]|--+[^>\r\n-])+-*|-+/;

export default grammar({
  name: 'webvtt',

  extras: $ => [],

  externals: $ => [$._newline, $._separator, $._text, $.cue_identifier, $._tag_start],

  rules: {
    document: $ => seq(
      $.header,
      repeat(seq($._separator, choice($.note, $.style, $.region))),
      optional(seq(
        $._separator,
        $.cue,
        repeat(seq($._separator, choice($.cue, $.note))),
      )),
      optional($._separator),
    ),

    header: $ => seq(
      optional($._bom),
      'WEBVTT',
      optional(seq($._space, optional($.header_text))),
      repeat(seq($._newline, $.header_metadata)),
    ),
    header_text: $ => token(lineText),
    header_metadata: $ => token(lineText),

    note: $ => seq(
      'NOTE',
      optional(seq($._space, optional($.comment))),
      repeat(seq($._newline, $.comment)),
    ),
    comment: $ => token(lineText),

    style: $ => seq(
      'STYLE', optional($._space),
      repeat(seq($._newline, $.style_text)),
    ),
    style_text: $ => token(lineText),

    region: $ => seq(
      'REGION', optional($._space),
      repeat(seq($._newline, $.region_settings)),
    ),
    region_settings: $ => seq(
      optional($._space),
      $.region_setting,
      repeat(seq($._space, $.region_setting)),
      optional($._space),
    ),
    region_setting: $ => choice(
      seq('id', ':', field('value', $.setting_value)),
      seq('width', ':', field('value', $.percentage)),
      seq('lines', ':', field('value', $.unsigned_integer)),
      seq(choice('regionanchor', 'viewportanchor'), ':',
        field('x', $.percentage), ',', field('y', $.percentage)),
      seq('scroll', ':', 'up'),
    ),

    cue: $ => seq(
      optional(seq(field('identifier', $.cue_identifier), $._newline)),
      $.cue_timings,
      optional(seq($._newline, $.cue_text)),
    ),
    cue_timings: $ => seq(
      field('start', $.timestamp),
      $._space, '-->', $._space,
      field('end', $.timestamp),
      repeat(seq($._space, $.cue_setting)),
      optional($._space),
    ),
    timestamp: $ => /(?:[0-9][0-9]+:)?[0-5][0-9]:[0-5][0-9]\.[0-9]{3}/,
    cue_setting: $ => choice(
      seq('vertical', ':', choice('rl', 'lr')),
      seq('line', ':', field('value', choice($.integer, $.percentage, 'auto')),
        optional(seq(',', field('alignment', choice('start', 'center', 'end'))))),
      seq('position', ':', field('value', $.percentage),
        optional(seq(',', field('alignment', choice('line-left', 'center', 'line-right'))))),
      seq('size', ':', field('value', $.percentage)),
      seq('align', ':', field('value', choice('start', 'center', 'end', 'left', 'right'))),
      seq('region', ':', field('value', $.setting_value)),
    ),
    integer: $ => /-?[0-9]+/,
    unsigned_integer: $ => /[0-9]+/,
    percentage: $ => /[0-9]+(?:\.[0-9]+)?%/,
    setting_value: $ => /[^\t\n\f\r ]+/,

    cue_text: $ => seq($._cue_line, repeat(seq($._newline, $._cue_line))),
    _cue_line: $ => repeat1(choice(
      $.text, $.start_tag, $.end_tag, $.timestamp_tag, $.entity,
    )),
    text: $ => choice($._text, token(prec(-1, choice('<', '&')))),
    start_tag: $ => tag($, /(?:c|b|i|u|ruby|rt|v|lang)(?:\.[^\t\n\f\r .>]+)*(?:[ \t]+[^\r\n>]*)?/),
    end_tag: $ => tag($, /\/(?:c|b|i|u|ruby|rt|v|lang)/),
    timestamp_tag: $ => tag($, /(?:[0-9][0-9]+:)?[0-5][0-9]:[0-5][0-9]\.[0-9]{3}/),
    entity: $ => /&(?:[A-Za-z][A-Za-z0-9]*|#[0-9]+|#x[0-9A-Fa-f]+);/,

    _space: $ => /[ \t]+/,
    _bom: $ => /\uFEFF/,
  },
});
