(set-logic QF_BV)
(assert (not (and true (= (_ bv24 32) (_ bv24 32)))))
(check-sat)
