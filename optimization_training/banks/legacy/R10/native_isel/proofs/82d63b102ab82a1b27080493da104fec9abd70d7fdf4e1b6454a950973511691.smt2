(set-logic QF_BV)
(assert (not (and true (= (_ bv65280 32) (_ bv65280 32)))))
(check-sat)
