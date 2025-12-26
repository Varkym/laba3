package datastructures

import (
	"encoding/binary"
	"io"
	"strings"
)

type Set struct {
	table         []Entry
	capacity      int
	numElements   int
	maxLoadFactor float64
}

func NewSet(cap int) *Set {
	if cap <= 0 {
		cap = 16
	}
	return &Set{
		table:         make([]Entry, cap),
		capacity:      cap,
		numElements:   0,
		maxLoadFactor: 0.6,
	}
}

func (s *Set) manualHash(value string) int {
	var hash uint64 = 5381
	for _, c := range value {
		hash = ((hash << 5) + hash) + uint64(c)
	}
	return int(hash % uint64(s.capacity))
}

func (s *Set) rehash() {
	oldTable := s.table
	s.capacity *= 2
	s.table = make([]Entry, s.capacity)
	s.numElements = 0

	for _, entry := range oldTable {
		if entry.State == ACTIVE {
			s.Add(entry.Value) // Value is stored in Value field of Entry, Key is unused or same
		}
	}
}

func (s *Set) Add(value string) {
	if s.Contains(value) {
		return
	}
	if float64(s.numElements)/float64(s.capacity) >= s.maxLoadFactor {
		s.rehash()
	}

	idx := s.manualHash(value)
	for i := 0; i < s.capacity; i++ {
		probeIdx := (idx + i) % s.capacity
		if s.table[probeIdx].State == EMPTY || s.table[probeIdx].State == DELETED {
			s.table[probeIdx] = Entry{Value: value, State: ACTIVE}
			s.numElements++
			return
		}
	}
}

func (s *Set) Remove(value string) {
	idx := s.manualHash(value)
	for i := 0; i < s.capacity; i++ {
		probeIdx := (idx + i) % s.capacity
		if s.table[probeIdx].State == EMPTY {
			return
		}
		if s.table[probeIdx].State == ACTIVE && s.table[probeIdx].Value == value {
			s.table[probeIdx].State = DELETED
			s.numElements--
			return
		}
	}
}

func (s *Set) Contains(value string) bool {
	idx := s.manualHash(value)
	for i := 0; i < s.capacity; i++ {
		probeIdx := (idx + i) % s.capacity
		if s.table[probeIdx].State == EMPTY {
			return false
		}
		if s.table[probeIdx].State == ACTIVE && s.table[probeIdx].Value == value {
			return true
		}
	}
	return false
}

func (s *Set) Size() int {
	return s.numElements
}

func (s *Set) Clear() {
	s.table = make([]Entry, s.capacity)
	s.numElements = 0
}

func (s *Set) GetElements() []string {
	elems := make([]string, 0, s.numElements)
	for _, entry := range s.table {
		if entry.State == ACTIVE {
			elems = append(elems, entry.Value)
		}
	}
	return elems
}

func (s *Set) Union(other *Set) *Set {
	res := NewSet(s.capacity + other.capacity)
	for _, v := range s.GetElements() {
		res.Add(v)
	}
	for _, v := range other.GetElements() {
		res.Add(v)
	}
	return res
}

func (s *Set) Intersection(other *Set) *Set {
	res := NewSet(s.capacity) // Estimate
	for _, v := range s.GetElements() {
		if other.Contains(v) {
			res.Add(v)
		}
	}
	return res
}

func (s *Set) Difference(other *Set) *Set {
	res := NewSet(s.capacity)
	for _, v := range s.GetElements() {
		if !other.Contains(v) {
			res.Add(v)
		}
	}
	return res
}

func (s *Set) Serialize() string {
	var sb strings.Builder
	first := true
	for _, entry := range s.table {
		if entry.State == ACTIVE {
			if !first {
				sb.WriteString(" ")
			}
			sb.WriteString(entry.Value)
			first = false
		}
	}
	return sb.String()
}

func (s *Set) Deserialize(str string) {
	s.Clear()
	if str == "" {
		return
	}
	parts := strings.Split(str, " ")
	for _, p := range parts {
		s.Add(p)
	}
}

func (s *Set) SerializeBinary(w io.Writer) error {
	size := int64(s.numElements)
	if err := binary.Write(w, binary.LittleEndian, size); err != nil {
		return err
	}
	for _, entry := range s.table {
		if entry.State == ACTIVE {
			strLen := int64(len(entry.Value))
			if err := binary.Write(w, binary.LittleEndian, strLen); err != nil {
				return err
			}
			if _, err := w.Write([]byte(entry.Value)); err != nil {
				return err
			}
		}
	}
	return nil
}

func (s *Set) DeserializeBinary(r io.Reader) error {
	s.Clear()
	var size int64
	if err := binary.Read(r, binary.LittleEndian, &size); err != nil {
		return err
	}
	for i := int64(0); i < size; i++ {
		var strLen int64
		if err := binary.Read(r, binary.LittleEndian, &strLen); err != nil {
			return err
		}
		buf := make([]byte, strLen)
		if _, err := io.ReadFull(r, buf); err != nil {
			return err
		}
		s.Add(string(buf))
	}
	return nil
}
