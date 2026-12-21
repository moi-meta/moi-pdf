;; Read Poppler's output as plain UTF-8. These tokens must occur in order.
(import (chezscheme))
(define text (call-with-port (open-input-file "out/report.txt") get-string-all))
(define (after needle start)
  (let loop ([i start])
    (let ([end (+ i (string-length needle))])
      (cond [(> end (string-length text)) (error 'pdf "missing or out of order" needle)]
            [(equal? (substring text i end) needle) end]
            [else (loop (+ 1 i))]))))
(define (ordered tokens)
  (fold-left (lambda (start token) (after token start)) 0 tokens))
(ordered '("گزارش اندازه‌گیری" "Row" "نوع" "Value" "جریان" "ولتاژ ورودی" "می‌رود" "سلام دنیا" "(°C)"
           "25 mA" "گزارش اندازه‌گیری" "26 mA" "50 mA" "گزارش اندازه‌گیری" "51 mA" "53 mA"))
(ordered (map (lambda (n) (format " ~a mA" (+ n 1))) (iota 53)))
(display "PASS all 53 extracted values, Persian words, ZWNJ and units in reading order\n")
