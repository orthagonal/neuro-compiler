(set-logic QF_BV)
(assert (not (and true (= (_ bv65280 64) (_ bv65280 64)))))
(check-sat)
